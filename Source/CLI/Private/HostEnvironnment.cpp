#include "HostEnvironnment.hpp"

std::string HostEnvironment::GetSystem()
{
#if defined(_WIN32)
    return "Windows";
#elif defined(__linux__)
    return "Linux";
#elif defined(__APPLE__)
    return "MacOS";
#else
    return "";
#endif
}

std::string HostEnvironment::GetCpuArchitecture()
{
#if defined(__x86_64__) || defined(_M_X64)
    return "X86_64";
#elif defined(__aarch64__) || defined(_M_ARM64)
    return "ARM64";
#elif defined(__i386__) || defined(_M_IX86)
    return "X86";
#elif defined(__arm__) || defined(_M_ARM)
    return "ARM";
#else
    return "";
#endif
}

std::string HostEnvironment::GetAbi()
{
#if defined(_WIN32) && defined(__MINGW32__)
    return "GNU";
#elif defined(_WIN32)
    return "MSVC";
#elif defined(__linux__)
    #if defined(OBT_LINUX_MUSL)
        return "MUSL";
    #else
        return "GNU";
    #endif
#elif defined(__APPLE__)
    return "Apple";
#else
    return "";
#endif
}