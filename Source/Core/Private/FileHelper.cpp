#include "FileHelper.hpp"
#include "CoreException.hpp"

#include <stdexcept>


#if defined(_WIN32)
    #include <windows.h>
#elif defined(__linux__)
    #include <unistd.h>
    #include <limits.h>
#endif

#define fs std::filesystem

fs::path OBT::GetExecutableRootPath()
{
#if defined(_WIN32)
    char buffer[MAX_PATH];
    GetModuleFileNameA(nullptr, buffer, MAX_PATH);
    return fs::path(buffer).parent_path();

#elif defined(__linux__)
    char buffer[PATH_MAX];
    ssize_t len = readlink("/proc/self/exe", buffer, sizeof(buffer));

    if (len == -1)
        throw CoreException("Unable to get executable path");

    return fs::path(std::string(buffer, len)).parent_path();
#endif
}

fs::path OBT::GetResourcesPath()
{
    return GetExecutableRootPath() / "Resources";
}

fs::path OBT::GetScriptsPath()
{
    return GetResourcesPath() / "Scripts";
}
