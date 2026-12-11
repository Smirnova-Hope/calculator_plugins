#include "plugin_manager.h"
#include "plugin_api.h"
#include <filesystem>
#include <iostream>
#include <stdexcept>

#ifndef _WIN32
    #include <dlfcn.h>
#endif

void LibraryCloser::operator()(LibHandle hDll) const {
    if (!hDll) return;
#ifdef _WIN32
    FreeLibrary(hDll);
#else
    dlclose(hDll);
#endif
}

void PluginManager::loadPlugins(const std::string& pluginDir,
    const std::function<void(const std::string&, const MathFunction&)>& registerCallback,
    std::vector<SafeLibraryPtr>& handles)
{
    namespace fs = std::filesystem;

    if (!fs::exists(pluginDir) || !fs::is_directory(pluginDir)) {
        std::cout << "Directory '" << pluginDir << "' not found. Creating one...\n";
        fs::create_directory(pluginDir);
        return;
    }

    for (const auto& entry : fs::directory_iterator(pluginDir)) {
        std::string ext = entry.path().extension().string();
        
#ifdef _WIN32
        if (ext != ".dll") continue;
#else
        if (ext != ".so" && ext != ".dylib") continue;
#endif

        LibHandle rawHandle = nullptr;
        GetPluginFunc getPlugin = nullptr;

#ifdef _WIN32
        rawHandle = LoadLibraryW(entry.path().wstring().c_str());
        if (!rawHandle) {
            std::cerr << "Failed to load library: " << entry.path().filename() << "\n";
            continue;
        }
        getPlugin = reinterpret_cast<GetPluginFunc>(GetProcAddress(rawHandle, "GetPlugin"));
#else
        rawHandle = dlopen(entry.path().c_str(), RTLD_LAZY);
        if (!rawHandle) {
            std::cerr << "Failed to load library: " << dlerror() << "\n";
            continue;
        }
        getPlugin = reinterpret_cast<GetPluginFunc>(dlsym(rawHandle, "GetPlugin"));
#endif

        SafeLibraryPtr hDll(rawHandle);

        if (!getPlugin) {
            std::cerr << "Error: 'GetPlugin' not found in " << entry.path().filename() << "\n";
            continue;
        }

        const Plugin* plugin = getPlugin();
        if (!plugin || !plugin->name || !plugin->func || plugin->version != 1) {
            std::cerr << "Error: Invalid plugin structure in " << entry.path().filename() << "\n";
            continue;
        }

        std::string funcName(plugin->name);
        MathFunc rawFunc = plugin->func;

        registerCallback(funcName, [rawFunc, funcName](double x) -> double {
            double result = 0.0;
            int status = 0;
            
            try {
                status = rawFunc(x, &result);
            }
            catch (...) {
                throw std::runtime_error("Unhandled exception inside plugin: " + funcName);
            }

            if (status != 0) {
                throw std::runtime_error("Plugin error code: " + std::to_string(status));
            }
            
            return result;
        });

        std::cout << "[Loaded plugin] Function '" << funcName << "' from " << entry.path().filename().string() << "\n";
        handles.push_back(std::move(hDll));
    }
}
