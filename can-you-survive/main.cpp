#include "Engine.h"
#include <filesystem>
#include <iostream>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

namespace fs = std::filesystem;

int main(int, char** argv) try
{
#ifdef _WIN32
    std::wstring path(32768, L'\0');
    auto length = GetModuleFileNameW(nullptr, path.data(), DWORD(path.size()));
    if (!length || length == path.size()) throw std::runtime_error("Cannot locate the game folder");
    path.resize(length);
    fs::current_path(fs::path(path).parent_path());
#elif defined(__linux__)
    fs::current_path(fs::canonical("/proc/self/exe").parent_path());
#else
    fs::current_path(fs::canonical(argv[0]).parent_path());
#endif
    Engine engine;
    engine.run();
    return 0;
}
catch (const std::exception& e) {
    std::string message = std::string(e.what()) + "\nPlease extract the complete game folder and try again.";
    std::cerr << message << '\n';
#ifdef _WIN32
    MessageBoxA(nullptr, message.c_str(), "Can You Survive?", MB_ICONERROR);
#endif
    return 1;
}
