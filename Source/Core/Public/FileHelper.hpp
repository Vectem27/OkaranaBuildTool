#pragma once


#include <filesystem>

namespace OBT 
{
    /**
     * @brief Get the tool root folder path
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
}