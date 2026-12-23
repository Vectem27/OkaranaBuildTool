#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace OBT
{
        
    struct FileCacheInfo
    {
        std::string module;
        std::filesystem::path file;
        std::vector<std::filesystem::path> dependencyFiles;
        std::string compileOptions;
    };

    struct FileMetaData
    {
        std::filesystem::file_time_type lastModifiedTime;
        uintmax_t fileSizeInBytes;
        std::optional<std::string> fileHash;

        bool Equal(const FileMetaData& other, bool bIncludeHash) const;
    };

    struct FileCache
    {
        std::filesystem::path file;
        FileMetaData fileMetaData;
        std::unordered_map<std::filesystem::path, FileMetaData> dependencyFilesMetaData;

        bool Equal(const FileCache& other, bool bIncludeHash, bool bIncludeDependencyHash) const;
    };

    enum class CacheHashPolicy
    {
        None,
        NoDependencyFiles,
        All
    };

    class PlannerCacheManager
    {
    public:
        PlannerCacheManager(const std::filesystem::path& cacheDirectory, CacheHashPolicy cacheHashPolicy = CacheHashPolicy::None);
        ~PlannerCacheManager();

        
        /**
         * @brief Checks if the specified file is up to date based on its cache information.
         * 
         * @note The function shouldn't throw exceptions; any errors should be handled internally.
         *
         * @param fileCacheInfo The cache information of the file to check.
         * @return true If the file is up to date.
         * @return false If the file is not up to date.
         */
        [[nodiscard]]
        bool IsFileUpToDate(const FileCacheInfo& fileCacheInfo) const;

        /**
         * @brief Updates the cache information for the specified file.
         *
         * @note The function shouldn't throw exceptions; any errors should be handled internally.
         *
         * @param fileCacheInfo The cache information of the file to update.
         */
        void UpdateFile(const FileCacheInfo& fileCacheInfo);

        [[nodiscard]]
        std::filesystem::path GetCacheDirectory() const;

    protected: // Cache utilities
        [[nodiscard]]
        FileCache ConstructFileCache(const FileCacheInfo& fileCacheInfo) const;

        [[nodiscard]]
        std::optional<FileCache> FetchFileCache(std::string_view moduleName, const std::filesystem::path& file) const;
        void UpdateFileCache(std::string_view moduleName, const FileCache& fileCache);

        [[nodiscard]]
        std::filesystem::path GetFileCachePath(std::string_view moduleName, const std::filesystem::path& file) const;

    protected: // Metadata utilities
        [[nodiscard]]
        std::filesystem::path GetNormalizedPath(const std::filesystem::path& path) const;
        
        [[nodiscard]]
        FileMetaData GetFileMetaData(const std::filesystem::path& path, bool bIncludeHash) const;

    private:
        std::filesystem::path cacheDirectory;
        CacheHashPolicy cacheHashPolicy;
        mutable std::unordered_map<std::filesystem::path, FileMetaData> cachedFileMetadata;
    };
}