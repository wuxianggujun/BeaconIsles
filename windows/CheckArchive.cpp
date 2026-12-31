#include "Archive.hpp"
#include <iostream>

// Read the finished portable EXE strictly as a resource, never run it or the embedded game.
int wmain(int argc,wchar_t** argv) {
    if(argc!=3 || !std::filesystem::create_directory(argv[2])) return 2;
    auto exe=LoadLibraryExW(argv[1],nullptr,LOAD_LIBRARY_AS_DATAFILE_EXCLUSIVE|LOAD_LIBRARY_AS_IMAGE_RESOURCE);
    if(!exe) return 3;
    int status=0;
    try {
        if(!FindResourceW(exe,MAKEINTRESOURCEW(1),RT_GROUP_ICON)) throw std::runtime_error("Icon missing");
        package::unpack(exe,argv[2]);
    } catch(const std::exception& error) { std::cerr<<error.what()<<'\n'; status=4; }
    FreeLibrary(exe);
    return status;
}
