#pragma once
#include <windows.h>
#include <filesystem>

namespace package {
namespace fs=std::filesystem;
// The caller supplies a new, private empty directory. Never overwrite existing files.
void unpack(HMODULE module, const fs::path& destination);
}
