#pragma once


#include <filesystem>
#include <string_view>

namespace OBT 
{
    /**
     * @brief Get the executable root folder path
     * 
     * @return std::filesystem::path 
     */
    std::filesystem::path GetExecutableRootPath();

    /**
     * @brief Get the tool resources folder path
     * 
     * @return std::filesystem::path 
     */
    std::filesystem::path GetResourcesPath();

    /**
     * @brief Get the tool script folder path
     * 
     * @return std::filesystem::path 
     */
    std::filesystem::path GetScriptsPath();

    /**
     * @brief Get the toolchain folder path
     * 
     * @return std::filesystem::path 
     */
    std::filesystem::path GetToolchainPath();

    /**
     * @brief Find a file path recursively inside a root directory
     * 
     * @param root The root directory
     * @param relativePath The relative path to find (can be a file with relative path)
     * @return std::filesystem::path Return the file path or empty path if failed
     */
    std::filesystem::path FindRelativePath(const std::filesystem::path& root, const std::filesystem::path& relativePath);

    /**
     * @brief Convert a std::filesystem::file_time_type to its string representation
     * 
     * @param time The file time to convert
     * @return std::string 
     */
    std::string FileTimeToString(std::filesystem::file_time_type time);

    /**
     * @brief Convert a string representation of file time to std::filesystem::file_time_type
     * 
     * @param value The string representation of the file time
     * @return std::filesystem::file_time_type 
     */
    std::filesystem::file_time_type StringToFileTime(const std::string& value);

    /**
     * @brief Check if a file path matches a given pattern
     * 
     * The pattern supports '*' as a wildcard character (except '/') and '**' to match any sequence of characters including '/'
     *
     * @param path The file path to check
     * @param pattern The pattern to match against (supports '*' as wildcard)
     * @return true If the path matches the pattern
     * @return false If the path does not match the pattern
     */
    bool DoesPathMatchPattern(const std::filesystem::path& path, std::string_view pattern);
}