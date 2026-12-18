#pragma once

#include <filesystem>
#include <unordered_map>

namespace OBT
{
    class MetaFileHelper
    {
    public:
        /** 
         * @brief Construct a new MetaFileHelper object
         * 
         * @throw CoreException if the build meta file cannot be opened or read
         * @param buildMetaFile Path to the build meta file
         */
        MetaFileHelper(const std::filesystem::path& buildMetaFile, bool createIfNotExists = false);

        std::unordered_map<std::string, std::string> GetMetaData() const;
        /**
         * @brief Get the value associated with a key in the build meta file
         * 
         * @param key The key to look up
         * @return The value associated with the key or empty string if no value found
         */
        std::string GetMetaDataValue(const std::string& key) const;
        void SetMetaData(const std::unordered_map<std::string, std::string>& metaData);
        void SetMetaDataValue(const std::string& key, const std::string& value);
    private:
        std::filesystem::path buildMetaFile;
    };
}