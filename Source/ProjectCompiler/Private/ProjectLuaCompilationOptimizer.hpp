#pragma once

#include <filesystem>
#include <vector>

namespace OBT
{
    struct FileOptInfo
    {
        std::filesystem::path inFile;
        std::filesystem::path outFile;
        std::vector<std::filesystem::path> dependencies;
        std::string compileOptions;
    };

    class ProjectLuaCompilationOptimizer
    {
    public:
        ProjectLuaCompilationOptimizer() = default;
        bool IsFileUpToDate(const FileOptInfo& fileInfo) const;
        void UpdateFile(const FileOptInfo& fileInfo);

    private:
        std::string GetFileHash(const std::filesystem::path& file) const;
        std::string GetCachedFileHash(const std::filesystem::path& metaFile) const;
    };
}