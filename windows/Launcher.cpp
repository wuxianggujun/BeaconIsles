#include "Archive.hpp"
#include <shlobj.h>
#include <stdexcept>

namespace fs=std::filesystem;
namespace {
struct RunDirectory {
    fs::path dir;
    bool keep=false;
    explicit RunDirectory(bool extract) {
        if(extract) dir=fs::current_path()/L"BeaconIsles-files";
        else {
            PWSTR root=nullptr;
            GUID id{};
            wchar_t guid[40]{};
            if(FAILED(CoCreateGuid(&id)) || !StringFromGUID2(id,guid,40) ||
               FAILED(SHGetKnownFolderPath(FOLDERID_LocalAppData,0,nullptr,&root)))
                throw std::runtime_error("Local app data unavailable");
            fs::path app=fs::path(root)/L"BeaconIsles";
            CoTaskMemFree(root);
            fs::create_directories(app);
            dir=app/(std::wstring(L"run-")+guid);
        }
        if(!fs::create_directory(dir)) throw std::runtime_error("Directory already exists");
    }
    ~RunDirectory() {
        if(keep) return;
        std::error_code ec;
        for(int n=0;n<5;++n) {
            fs::remove_all(dir,ec);
            if(!ec) break;
            Sleep(100);
        }
    }
};
}

int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR command,int) {
    const bool extract=std::wstring_view(command)==L"--extract";
    try {
        RunDirectory folder(extract);
        package::unpack(instance,folder.dir);
        if(extract) { folder.keep=true; return 0; }
        const auto game=folder.dir/L"BeaconIsles.exe";
        std::wstring args=L"\""+game.wstring()+L"\"";
        STARTUPINFOW start{};
        start.cb=sizeof(start);
        PROCESS_INFORMATION proc{};
        if(!CreateProcessW(game.c_str(),args.data(),nullptr,nullptr,FALSE,0,nullptr,folder.dir.c_str(),&start,&proc))
            throw std::runtime_error("Cannot launch game");
        CloseHandle(proc.hThread);
        WaitForSingleObject(proc.hProcess,INFINITE);
        DWORD code=1;
        GetExitCodeProcess(proc.hProcess,&code);
        CloseHandle(proc.hProcess);
        return int(code);
    } catch(...) {
        MessageBoxW(nullptr,extract?L"无法解包。请使用可写目录，并确认 BeaconIsles-files 不存在。":
            L"无法展开或启动游戏。请检查文件完整性，并为本地应用数据保留 100 MB 可用空间。",
            L"浮灯群岛 · Beacon Isles",MB_OK|MB_ICONERROR);
        return 1;
    }
}
