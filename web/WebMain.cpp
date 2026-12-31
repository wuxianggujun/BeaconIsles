#include "Controls.hpp"
#include "render/bgfx/BgfxRenderDevice.hpp"
#include <tina/core/io/ApplicationPaths.hpp>
#include <tina/core/time/MonotonicClock.hpp>
#include <tina/platform/html5/Html5PlatformFactory.hpp>
#include <tina/runtime/EngineHost.hpp>
#include <tina/runtime/GameApplication.hpp>
#include <tina/runtime/spi/EngineCompositionFactories.hpp>
#include <tina/task/disabled/DisabledTaskSystemFactory.hpp>
#include <emscripten/em_asm.h>
#include <emscripten/emscripten.h>
#include <cstdio>

namespace isles {
namespace {
Tina::EngineCompositionFactories factories() {
    return {
        .createMonotonicClock=[]() -> C::Result<std::unique_ptr<C::IMonotonicClock>> {
            return std::unique_ptr<C::IMonotonicClock>{std::make_unique<C::SteadyMonotonicClock>()};
        },
        .createTaskSystem=Tina::Task::createDisabledTaskSystem,
        .platformRender=Tina::WindowSurfacePlatformRenderFactories{
            .createWindowSurfacePlatformBackend=[](const Tina::Platform::PlatformBackendCreateParams& base) {
                return Tina::Platform::createHtml5WindowSurfacePlatformBackend({.base=base,.canvasSelector="#canvas"});
            },
            .createWindowSurfaceRenderDevice=Tina::Render::Bgfx::createBgfxRenderDevice,
        },
    };
}

void report(const C::Error& error) {
    std::fprintf(stderr,"Tina %u/%u: %s\n",unsigned(error.code.domain),unsigned(error.code.value),error.message.c_str());
    for (const auto& context:error.context)
        std::fprintf(stderr,"%s: %s\n",context.operation.c_str(),context.detail.c_str());
    EM_ASM({ Module['showFailure'](UTF8ToString($0)); },error.message.c_str());
}

struct BrowserApp final : Tina::IGameApplication {
    Game* state=nullptr;
    C::Result<std::unique_ptr<Tina::IGameState>> createInitialState(Tina::GameStartupContext&) override {
        const bool touch=EM_ASM_INT({ return window.matchMedia('(pointer: coarse)').matches ? 1 : 0; });
        auto game=std::make_unique<Game>(touch);
        state=game.get();
        return std::unique_ptr<Tina::IGameState>(std::move(game));
    }
    void onShutdown(Tina::GameShutdownContext&) noexcept override {
        EM_ASM({ Module['suspendGame']=null; });
        state=nullptr;
    }
};

// The browser owns the schedule. One callback holds the session until Tina has
// finished teardown, including a pending stop after a startup or frame failure.
struct Session {
    BrowserApp app;
    std::unique_ptr<Tina::EngineHost> host;
    bool first=true;
};

void frame(void* opaque) {
    auto* session=static_cast<Session*>(opaque);
    auto& host=*session->host;
    bool finished=false;
    if (host.isStopping()) {
        auto status=host.stop(session->app);
        if (!status && host.isStopping()) return;
    } else {
        auto result=host.tick(session->app);
        if (!result) {
            report(result.error());
            if (host.isStopping()) return;
        } else if (!*result) {
            if (session->first) {
                session->first=false;
                EM_ASM({ Module['firstFrame'](); });
            }
            return;
        } else {
            finished=true;
        }
    }
    emscripten_cancel_main_loop();
    delete session;
    if (finished) EM_ASM({ Module['finishGame'](); });
}
} // namespace

extern "C" EMSCRIPTEN_KEEPALIVE void beacon_suspend(Game* game) {
    game->suspend();
}

int launch() {
    auto root=C::ContentRoot::Create(TINA_WEB_CONTENT_ROOT);
    if (!root) { report(root.error()); return 1; }
    auto config=Tina::EngineConfig::Defaults();
    config.applicationName="BeaconIsles";
    config.contentRoot=std::move(*root);
    config.primaryWindow.title="浮灯群岛 · Beacon Isles";
    config.primaryWindow.initialLogicalExtent={1280,720};
    config.primaryWindow.initiallyVisible=true;
    config.primaryWindow.resizable=true;
    configureInput(config,false);
    auto engine=Tina::EngineHost::Create(config,factories());
    if (!engine) { report(engine.error()); return 1; }
    auto session=std::make_unique<Session>();
    session->host=std::move(*engine);
    if (auto status=session->host->start(session->app); !status) {
        report(status.error());
        if (!session->host->isStopping()) return 1;
    } else {
        EM_ASM({
            const state=$0;
            Module['suspendGame']=() => Module['_beacon_suspend'](state);
        },session->app.state);
    }
    emscripten_set_main_loop_arg(frame,session.release(),0,false);
    return 0;
}
} // namespace isles

int main() { return isles::launch(); }
