#include "Archive.hpp"
#include <miniz.h>
#include <stdexcept>
#include <vector>

namespace package {
namespace {
struct Reader {
    mz_zip_archive zip{};
    ~Reader() { mz_zip_reader_end(&zip); }
};
fs::path safePath(const char* name) {
    const std::string leaf(name);
    if(leaf.empty() || leaf.front()=='/' || leaf.back()=='/' || leaf.find("..")!=std::string::npos ||
       leaf.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.-_+/")!=std::string::npos)
        throw std::runtime_error("Invalid archive entry");
    return fs::path(leaf);
}
}
void unpack(HMODULE module,const fs::path& destination) {
    HRSRC entry=FindResourceW(module,MAKEINTRESOURCEW(101),RT_RCDATA);
    auto resource=entry?LoadResource(module,entry):nullptr;
    Reader reader;
    auto zip=&reader.zip;
    if(!resource || !mz_zip_reader_init_mem(zip,LockResource(resource),SizeofResource(module,entry),0))
        throw std::runtime_error("Missing game data");
    const auto count=mz_zip_reader_get_num_files(zip);
    size_t total=0;
    for(mz_uint i=0;i<count;++i) {
        mz_zip_archive_file_stat stat{};
        if(!mz_zip_reader_file_stat(zip,i,&stat) || stat.m_is_encrypted || stat.m_uncomp_size>96*1024*1024 ||
           (total+=stat.m_uncomp_size)>256*1024*1024) throw std::runtime_error("Invalid size");
        if(stat.m_is_directory) continue;
        auto path=destination/safePath(stat.m_filename);
        fs::create_directories(path.parent_path());
        std::vector<unsigned char> bytes(size_t(stat.m_uncomp_size)+1);
        if(!mz_zip_reader_extract_to_mem(zip,i,bytes.data(),bytes.size(),0))
            throw std::runtime_error("Corrupt archive");
        HANDLE output=CreateFileW(path.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(output==INVALID_HANDLE_VALUE) throw std::runtime_error("Create file failed");
        DWORD written=0;
        bool ok=WriteFile(output,bytes.data(),DWORD(stat.m_uncomp_size),&written,nullptr);
        CloseHandle(output);
        if(!ok || written!=stat.m_uncomp_size) throw std::runtime_error("Write failed");
    }
    if(!fs::is_regular_file(destination/L"BeaconIsles.exe") || !fs::is_regular_file(destination/L"content/catalog.pck"))
        throw std::runtime_error("Incomplete game");
}
}
