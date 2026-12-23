#include "PlannerCacheManager.hpp"
#include "FileHashHelper.hpp"
#include "FileHelper.hpp"
#include "PlannerException.hpp"

#include "MetaFileHelper.hpp"
#include <cstdint>
#include <print>

namespace OBT
{

PlannerCacheManager::PlannerCacheManager(const std::filesystem::path& cacheDirectory, CacheHashPolicy cacheHashPolicy)
    : cacheDirectory(cacheDirectory), cacheHashPolicy(cacheHashPolicy)
{}

PlannerCacheManager::~PlannerCacheManager() = default;

bool PlannerCacheManager::IsFileUpToDate(const FileCacheInfo& fileCacheInfo) const
{
    try
    {
        auto fileCacheOpt = FetchFileCache(fileCacheInfo.module, fileCacheInfo.file);
        if (!fileCacheOpt.has_value())
            return false;

        const auto& fileCache = fileCacheOpt.value();
        const auto currentFileCache = ConstructFileCache(fileCacheInfo);

        const bool bIncludeHash = cacheHashPolicy != CacheHashPolicy::None;
        const bool bIncludeDependencyHash = cacheHashPolicy == CacheHashPolicy::All;

        return fileCache.Equal(currentFileCache, bIncludeHash, bIncludeDependencyHash);
    }
    catch (const std::exception& e)
    {
        // TODO: Log error
        std::println("Failed to check if file is up to date for: {} Error: {}", fileCacheInfo.file.string(), e.what());
        return false;
    }
    catch (...)
    {
        // TODO: Log unknown error
        std::println("Failed to check if file is up to date for: {}", fileCacheInfo.file.string());
        return false;
    }
}

void PlannerCacheManager::UpdateFile(const FileCacheInfo& fileCacheInfo)
{
    try
    {
        const auto fileCache = ConstructFileCache(fileCacheInfo);
        UpdateFileCache(fileCacheInfo.module, fileCache);
    }
    catch (const std::exception& e)
    {
        // TODO: Log error
        std::println("Failed to update file cache for: {} Error: {}", fileCacheInfo.file.string(), e.what());
    }
    catch (...)
    {
        // TODO: Log unknown error
        std::println("Failed to update file cache for: {}", fileCacheInfo.file.string());
    }
}

std::filesystem::path PlannerCacheManager::GetCacheDirectory() const
{ 
    return cacheDirectory;
}

FileCache PlannerCacheManager::ConstructFileCache(const FileCacheInfo& fileCacheInfo) const
{
    try
    {
        const bool bIncludeHash = cacheHashPolicy != CacheHashPolicy::None;

        FileCache fileCache;
        fileCache.file = fileCacheInfo.file;
        fileCache.fileMetaData = GetFileMetaData(fileCacheInfo.file, bIncludeHash);

        const bool bIncludeDepHash = cacheHashPolicy == CacheHashPolicy::All;
        for (const auto& dependencyFile : fileCacheInfo.dependencyFiles)
            fileCache.dependencyFilesMetaData[dependencyFile] = GetFileMetaData(dependencyFile, bIncludeDepHash);

        return fileCache;
    }
    catch (const std::exception& e)
    {
        // TODO: Log error
        throw PlannerException("Failed to construct file cache for: " + fileCacheInfo.file.filename().string() + " Error: " + e.what());
    }
}

const std::string META_FIELD_FILE_KEY = "FILE";
const std::string META_FIELD_LAST_MODIFIED_TIME_KEY = "LAST_MODIFIED_TIME";
const std::string META_FIELD_FILE_SIZE_IN_BYTES_KEY = "FILE_SIZE_IN_BYTES";
const std::string META_FIELD_FILE_HASH_KEY = "FILE_HASH";
const std::string META_FIELD_DEPENDENCY_COUNT = "DEPENDENCY_COUNT";
const std::string META_FIELD_DEPENDENCY_BASE = "DEPENDENCY_";

std::optional<FileCache> PlannerCacheManager::FetchFileCache(std::string_view moduleName, const std::filesystem::path& file) const
{
    try
    {
        auto fileCachePath = GetFileCachePath(moduleName, file);
        MetaFileHelper metaFileHelper(fileCachePath, false);

        FileCache fileCache;
        fileCache.file = metaFileHelper.GetMetaDataValue(META_FIELD_FILE_KEY);
        fileCache.fileMetaData = FileMetaData{
            .lastModifiedTime = StringToFileTime(metaFileHelper.GetMetaDataValue(META_FIELD_LAST_MODIFIED_TIME_KEY)),
            .fileSizeInBytes = std::stoull(metaFileHelper.GetMetaDataValue(META_FIELD_FILE_SIZE_IN_BYTES_KEY)),
            .fileHash = metaFileHelper.GetMetaDataValue(META_FIELD_FILE_HASH_KEY)
        };

        const int dependencyCount = std::stoi(metaFileHelper.GetMetaDataValue(META_FIELD_DEPENDENCY_COUNT));

        for (int i = 0; i < dependencyCount; ++i)
        {
            const auto depInfo = metaFileHelper.GetMetaDataValue(META_FIELD_DEPENDENCY_BASE + std::to_string(i));
            std::istringstream stream(depInfo);
            std::filesystem::path depFile;
            std::string depFileLastModifiedTimeStr;
            uintmax_t depFileSizeInBytes;
            std::string depFileHash;

            stream >> depFile >> depFileLastModifiedTimeStr >> depFileSizeInBytes >> depFileHash;

            FileMetaData depFileMetaData{
                .lastModifiedTime = StringToFileTime(depFileLastModifiedTimeStr),
                .fileSizeInBytes = depFileSizeInBytes,
                .fileHash = depFileHash
            };
            fileCache.dependencyFilesMetaData[depFile] = depFileMetaData;
        }

        return fileCache;
    }
    catch (const std::exception& e)
    {
        // TODO: Log error
        std::println("Failed to fetch file cache for: {} Error: {}", file.string(), e.what());
        return std::nullopt;
    }
}

void PlannerCacheManager::UpdateFileCache(std::string_view moduleName, const FileCache& fileCache)
{
    try
    {
        auto fileCachePath = GetFileCachePath(moduleName, fileCache.file);
        MetaFileHelper metaFileHelper(fileCachePath, true);

        metaFileHelper.SetMetaDataValue(META_FIELD_FILE_KEY, fileCache.file.string());
        metaFileHelper.SetMetaDataValue(META_FIELD_LAST_MODIFIED_TIME_KEY, FileTimeToString(fileCache.fileMetaData.lastModifiedTime));
        metaFileHelper.SetMetaDataValue(META_FIELD_FILE_SIZE_IN_BYTES_KEY, std::to_string(fileCache.fileMetaData.fileSizeInBytes));
        metaFileHelper.SetMetaDataValue(META_FIELD_FILE_HASH_KEY, fileCache.fileMetaData.fileHash.value_or(""));

        metaFileHelper.SetMetaDataValue(META_FIELD_DEPENDENCY_COUNT, std::to_string(fileCache.dependencyFilesMetaData.size()));
        int i = 0;
        for (const auto& [depFile, depMetaData] : fileCache.dependencyFilesMetaData)
        {
            std::ostringstream depInfo;
            depInfo << depFile.string() << " " << FileTimeToString(depMetaData.lastModifiedTime) << " " << depMetaData.fileSizeInBytes << " " << depMetaData.fileHash.value_or("");
            metaFileHelper.SetMetaDataValue(META_FIELD_DEPENDENCY_BASE + std::to_string(i), depInfo.str());
            ++i;
        }
    }
    catch (const std::exception& e)
    {
        //throw PlannerException("Failed to update file cache for: " + fileCachePath.string() + " Error: " + e.what());
        // TODO: Log error
        std::println("Failed to update file cache for: {} Error: {}", fileCache.file.string(), e.what());
    }
}

std::filesystem::path PlannerCacheManager::GetFileCachePath(std::string_view moduleName, const std::filesystem::path& file) const
{
    return cacheDirectory / moduleName / file.filename();
}


std::filesystem::path PlannerCacheManager::GetNormalizedPath(const std::filesystem::path& path) const
{
    try 
    {
        return std::filesystem::weakly_canonical(path);
    } 
    catch (const std::exception& e) 
    {
        throw PlannerException("Failed to get normalized path for: " + path.string() + " Error: " + e.what());
    }
}

FileMetaData PlannerCacheManager::GetFileMetaData(const std::filesystem::path& path, bool bIncludeHash) const
{
    const auto normalizedPath = GetNormalizedPath(path);
    if (!std::filesystem::exists(normalizedPath))
        throw PlannerException("File does not exist: " + normalizedPath.string());


    if (cachedFileMetadata.contains(normalizedPath))
    {
        auto& cachedMetaData = cachedFileMetadata.at(normalizedPath);
        if (bIncludeHash && cachedMetaData.fileHash.has_value()) // Don't return the cached cache if hash is required but not available
            return cachedMetaData;
    }

    try 
    {
        FileMetaData metaData;
        metaData.lastModifiedTime = std::filesystem::last_write_time(normalizedPath);
        metaData.fileSizeInBytes = std::filesystem::file_size(normalizedPath);
        metaData.fileHash = std::nullopt; // Initialize file hash as empty, can be updated based on CacheHashPolicy

        if (bIncludeHash)
            metaData.fileHash = ComputeFileHash(normalizedPath);

        cachedFileMetadata[normalizedPath] = metaData;
        return metaData;
    } 
    catch (const std::exception& e)
    {
        throw PlannerException("Failed to get file metadata for: " + normalizedPath.string() + " Error: " + e.what());
    }
}

bool FileMetaData::Equal(const FileMetaData& other, bool bIncludeHash) const
{
    return lastModifiedTime == other.lastModifiedTime &&
           fileSizeInBytes == other.fileSizeInBytes &&
           (!bIncludeHash || fileHash == other.fileHash);
}

bool FileCache::Equal(const FileCache& other, bool bIncludeHash, bool bIncludeDependencyHash) const
{
    if (file != other.file)
        return false;

    if (bIncludeHash && !(fileMetaData.Equal(other.fileMetaData, bIncludeHash)))
        return false;

    if (dependencyFilesMetaData.size() != other.dependencyFilesMetaData.size())
        return false;

    for (const auto& [depFile, depMetaData] : dependencyFilesMetaData)
    {
        auto it = other.dependencyFilesMetaData.find(depFile);
        if (it == other.dependencyFilesMetaData.end())
            return false;

        if (!(depMetaData.Equal(it->second, bIncludeDependencyHash)))
            return false;
    }
    return true;
}


}