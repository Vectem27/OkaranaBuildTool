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
}