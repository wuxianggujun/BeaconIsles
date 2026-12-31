#include "Game.hpp"
#include <tina/android/AndroidEngine.hpp>
#include <tina/runtime/GameApplication.hpp>
#include <android/log.h>
#include <android/native_window_jni.h>
#include <jni.h>
#include <stdexcept>
#include <thread>

namespace {
using namespace isles;
using Window = std::unique_ptr<ANativeWindow, decltype(&ANativeWindow_release)>;

template<typename T> void check(const T& result, const char* stage) {
    if (result) return;
    const auto& error=result.error();
    throw std::runtime_error(std::string(stage)+" ["+std::to_string(error.code.value)+"] "+error.message);
}

// The Activity owns one session. All calls (including teardown) are serialized on its worker.
struct Session final : Tina::IGameApplication {
    Window current{nullptr,ANativeWindow_release}, retired{nullptr,ANativeWindow_release};
    Tina::Android::EngineInstance engine;
    std::string directory;
    Game* game=nullptr;
    bool active=false, bound=false, presented=false;

    C::Result<std::unique_ptr<Tina::IGameState>> createInitialState(Tina::GameStartupContext&) override {
        auto state=std::make_unique<Game>(true);
        game=state.get();
        return std::unique_ptr<Tina::IGameState>(std::move(state));
    }
    void onShutdown(Tina::GameShutdownContext&) noexcept override { game=nullptr; }

    void bind(Window next,float density) {
        if (!next) throw std::runtime_error("Android Surface unavailable");
        int w=ANativeWindow_getWidth(next.get()), h=ANativeWindow_getHeight(next.get());
        if (w<1 || h<1 || density<=0) throw std::runtime_error("Invalid display dimensions");
        ANativeWindow_setBuffersGeometry(next.get(),w,h,WINDOW_FORMAT_RGBX_8888);
        const Tina::Platform::AndroidNativeWindowHandle handle{reinterpret_cast<uintptr_t>(next.get())};
        const Tina::Platform::FramebufferExtent size{unsigned(w),unsigned(h)};
        const Tina::Platform::ContentScale scale{density,density};
        if (active) {
            check(engine.platform->onNativeWindowCreated(handle,size,scale),"Surface rebind");
            // bgfx may still be presenting on the last window. Keep it pinned across a rebind,
            // including the case of several surface changes before a single new tick.
            if (current.get()!=next.get()) {
                if (!retired || presented) retired=std::move(current);
                current=std::move(next); presented=false;
            }
        } else {
            auto root=C::ContentRoot::Create(directory);
            check(root,"Game files");
            auto config=Tina::EngineConfig::Defaults();
            config.applicationName="BeaconIsles";
            config.contentRoot=std::move(*root);
            config.primaryWindow.title="Beacon Isles";
            config.primaryWindow.initialLogicalExtent={1280,720};
            config.primaryWindow.initiallyVisible=true;
            config.inputActions.bindings.clear();
            Tina::Android::CreateEngineOptions options;
            options.window.window=handle;
            options.window.framebufferExtent=size;
            options.window.contentScale=scale;
            current=std::move(next);
            auto created=Tina::Android::CreateEngine(config,std::move(options));
            check(created,"Tina Android");
            engine=std::move(*created);
            check(engine.host->start(*this),"Game startup");
            active=true;
        }
        bound=true;
    }
    void suspend(bool detach) {
        if (!active) return;
        if (game) game->suspend();
        if (detach && bound) {
            bound=false;
            check(engine.platform->onNativeWindowDestroyed(),"Surface release");
        }
    }
    bool tick() {
        if (!active || !bound) return true;
        auto result=engine.host->tick(*this);
        if (!result || result->has_value()) active=false;
        check(result,"Game frame");
        presented=true;
        return active;
    }
    ~Session() override {
        if (engine.host && (active || engine.host->isStopping())) {
            do {
                auto status=engine.host->stop(*this);
                if (!status) __android_log_print(ANDROID_LOG_WARN,"BeaconIsles","Stop: %s",status.error().message.c_str());
                if (engine.host->isStopping()) std::this_thread::sleep_for(std::chrono::milliseconds(15));
            } while (engine.host->isStopping());
        }
        engine.host.reset(); // Both ANativeWindow references must outlive the renderer.
    }
};

Session& session(jlong value) { return *reinterpret_cast<Session*>(value); }
template<typename F> jlong protect(JNIEnv* env,F fn) noexcept {
    try { return fn(); }
    catch(const std::exception& ex) {
        __android_log_print(ANDROID_LOG_ERROR,"BeaconIsles","%s",ex.what());
        env->ThrowNew(env->FindClass("java/lang/IllegalStateException"),ex.what());
    } catch(...) { env->ThrowNew(env->FindClass("java/lang/IllegalStateException"),"Tina native failure"); }
    return 0;
}
}

extern "C" {
JNIEXPORT jlong JNICALL Java_dev_tina_beaconisles_BeaconActivity_create(JNIEnv* env,jclass,jstring path) {
    return protect(env,[&]() -> jlong {
        auto state=std::make_unique<Session>();
        const char* root=env->GetStringUTFChars(path,nullptr);
        if (!root) return 0;
        try { state->directory=root; } catch(...) { env->ReleaseStringUTFChars(path,root); throw; }
        env->ReleaseStringUTFChars(path,root);
        return reinterpret_cast<jlong>(state.release());
    });
}
JNIEXPORT void JNICALL Java_dev_tina_beaconisles_BeaconActivity_bind(JNIEnv* env,jclass,jlong id,jobject surface,jfloat scale) {
    protect(env,[&] { session(id).bind(Window(ANativeWindow_fromSurface(env,surface),ANativeWindow_release),scale); return 0; });
}
JNIEXPORT void JNICALL Java_dev_tina_beaconisles_BeaconActivity_pause(JNIEnv* env,jclass,jlong id,jboolean detach) {
    protect(env,[&] { session(id).suspend(detach); return 0; });
}
JNIEXPORT void JNICALL Java_dev_tina_beaconisles_BeaconActivity_tap(JNIEnv* env,jclass,jlong id,jfloat x,jfloat y,jboolean back) {
    protect(env,[&] {
        auto& s=session(id);
        if(s.active && s.bound && s.game) s.game->enqueueTap(back?std::nullopt:std::optional<isles::Point>{{x,y}});
        return 0;
    });
}
JNIEXPORT jboolean JNICALL Java_dev_tina_beaconisles_BeaconActivity_tick(JNIEnv* env,jclass,jlong id) {
    return protect(env,[&] { return session(id).tick(); })?JNI_TRUE:JNI_FALSE;
}
JNIEXPORT void JNICALL Java_dev_tina_beaconisles_BeaconActivity_dispose(JNIEnv*,jclass,jlong id) {
    delete reinterpret_cast<Session*>(id);
}
}
