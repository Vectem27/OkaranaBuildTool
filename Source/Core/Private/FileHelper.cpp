#include "FileHelper.hpp"
#include "CoreException.hpp"

#include <filesystem>
#include <stdexcept>


#if defined(_WIN32)
    #include <windows.h>
#elif defined(__APPLE__)
    #include <mach-o/dyld.h>
    #include <vector>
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

#elif defined(__APPLE__)
    uint32_t size = 0;
    _NSGetExecutablePath(nullptr, &size);
    std::vector<char> buffer(size);
    if (_NSGetExecutablePath(buffer.data(), &size) != 0)
        throw CoreException("Unable to get executable path");
    return fs::canonical(buffer.data()).parent_path();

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

fs::path OBT::GetToolchainPath()
{
    return GetResourcesPath() / "ToolChains";
}

fs::path OBT::FindRelativePath(const std::filesystem::path& root, const std::filesystem::path& relativePath)
{
    if (!fs::is_directory(root))
        return {};

    if (fs::exists(root / relativePath))
        return root / relativePath;

    for (const auto& entry : fs::recursive_directory_iterator(root))
    {
        const fs::path candidate = entry.path() / relativePath;

        if (fs::exists(candidate))
            return candidate;
    }

    return {};
}

std::string OBT::FileTimeToString(std::filesystem::file_time_type time)
{
    using namespace std::chrono;

    auto systemTime = time_point_cast<nanoseconds>(
        time - std::filesystem::file_time_type::clock::now()
        + system_clock::now()
    );

    return std::to_string(systemTime.time_since_epoch().count());
}

std::filesystem::file_time_type OBT::StringToFileTime(const std::string& value)
{
    using namespace std::chrono;

    auto timestamp = nanoseconds(std::stoll(value));

    auto systemTime = system_clock::time_point(timestamp);

    return std::filesystem::file_time_type::clock::now()
        + (systemTime - system_clock::now());
}

bool OBT::DoesPathMatchPattern(const std::filesystem::path& path, std::string_view pattern)
{
    std::string normalizedPattern(pattern);
    std::string normalizedPath(path);

    std::replace(normalizedPattern.begin(), normalizedPattern.end(), '\\', '/');
    std::replace(normalizedPath.begin(), normalizedPath.end(), '\\', '/');

    const auto match = [&](auto&& self, size_t p, size_t s) -> bool {
        if (p == normalizedPattern.size())
            return s == normalizedPath.size();

        if (normalizedPattern[p] == '*')
        {
            const bool recursive =
                p + 1 < normalizedPattern.size() &&
                normalizedPattern[p + 1] == '*';

            size_t next = p + (recursive ? 2 : 1);

            if (recursive && next < normalizedPattern.size() &&
                normalizedPattern[next] == '/')
            {
                ++next;

                if (self(self, next, s))
                    return true;
            }

            if (self(self, next, s))
                return true;

            for (size_t i = s; i < normalizedPath.size(); ++i)
            {
                if (!recursive && normalizedPath[i] == '/')
                    break;

                if (self(self, next, i + 1))
                    return true;
            }

            return false;
        }

        if (s == normalizedPath.size() ||
            normalizedPattern[p] != normalizedPath[s])
            return false;

        return self(self,   p + 1, s + 1);
    };

    auto res = match(match, 0, 0);
    return res;
}
