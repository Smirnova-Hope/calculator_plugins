#pragma once
#include <string>
#include <vector>
#include <functional>
#include <memory>
#include <type_traits>
#include "expression_parser.h" 

#ifdef _WIN32
    #include <windows.h>
    using LibHandle = HMODULE;
#else
    using LibHandle = void*;
#endif

struct LibraryCloser {
    void operator()(LibHandle hDll) const;
};

using SafeLibraryPtr = std::unique_ptr<std::remove_pointer_t<LibHandle>, LibraryCloser>;

class PluginManager {
public:
    static void loadPlugins(const std::string& pluginDir,
        const std::function<void(const std::string&, const MathFunction&)>& registerCallback,
        std::vector<SafeLibraryPtr>& handles);
};
