#pragma once
#include <cstdint>
#include <functional> 

using MathFunc = int (*)(double, double*);

using MathFunction = std::function<double(double)>; 

struct Plugin {
    std::uint32_t version;
    const char* name;
    MathFunc func;
};

using GetPluginFunc = const Plugin* (*)();

#ifdef _WIN32
#define PLUGIN_EXPORT extern "C" __declspec(dllexport)
#else
#define PLUGIN_EXPORT extern "C" __attribute__((visibility("default")))
#endif
