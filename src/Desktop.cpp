#include "Controls.hpp"
#include <tina/core/io/ApplicationPaths.hpp>
#include <tina/desktop/DesktopEngine.hpp>
#include <tina/runtime/GameApplication.hpp>
#include <windows.h>

namespace isles {
class Application final: public Tina::IGameApplication {
public:
    C::Result<std::unique_ptr<Tina::IGameState>> createInitialState(Tina::GameStartupContext&) override {
        return std::make_unique<Game>();
    }
};

C::Status run() {
    auto directory=C::applicationDirectory();
    if (!directory) return C::failure(directory.error());
    auto root=C::ContentRoot::Create(*directory);
    if (!root) return C::failure(root.error());
    auto config=Tina::EngineConfig::Defaults();
    config.applicationName="BeaconIsles";
    config.contentRoot=std::move(*root);
    config.primaryWindow.title="浮灯群岛  /  Beacon Isles   ·   Tina 0.6.0";
    config.primaryWindow.initialLogicalExtent={1280,720};
    config.primaryWindow.initiallyVisible=true;
    config.primaryWindow.resizable=true;
    config.renderVsync=true;
    configureInput(config,true);
    auto engine=Tina::Desktop::CreateEngine(config);
    if (!engine) return C::failure(engine.error());
    Application application;
    auto exit=(*engine)->run(application);
    if (!exit) return C::failure(exit.error());
    return {};
}
} // namespace isles

int WINAPI wWinMain(HINSTANCE,HINSTANCE,PWSTR,int) {
    try {
        auto result=isles::run();
        if (result) return 0;
        auto& err=result.error();
        std::string msg=err.message+" ("+std::to_string(err.code.value)+")";
        for (auto& context:err.context) msg+="\n"+context.operation+"  "+context.detail;
        MessageBoxA(nullptr,msg.c_str(),"Beacon Isles | Tina",MB_ICONERROR);
    } catch (const std::exception& error) {
        MessageBoxA(nullptr,error.what(),"Beacon Isles",MB_ICONERROR);
    }
    return 1;
}
