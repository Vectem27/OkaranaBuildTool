#include "MetaFileHelper.hpp"

#include <fstream>
#include <filesystem>

#include "CoreException.hpp"

using namespace OBT;

MetaFileHelper::MetaFileHelper(const std::filesystem::path& buildMetaFile, bool createIfNotExists)
    : buildMetaFile(buildMetaFile)
{
    if (!std::filesystem::exists(this->buildMetaFile))
    {   
        if (!createIfNotExists)
            throw CoreException("Build meta file does not exist: " + this->buildMetaFile.string());

        std::filesystem::create_directories(this->buildMetaFile.parent_path());
        std::ofstream metaFile(this->buildMetaFile);
        if (!metaFile)
            throw CoreException("Failed to create build meta file: " + this->buildMetaFile.string());
    }
}


std::unordered_map<std::string, std::string> MetaFileHelper::GetMetaData() const
{
    std::unordered_map<std::string, std::string> metaData;

    std::ifstream metaFile(buildMetaFile);
    if (!metaFile)
        throw CoreException("Failed to open build meta file: " + buildMetaFile.string());

    std::string curLine;

    while (std::getline(metaFile, curLine)) 
    {
        const auto firstSpace = curLine.find(' ');
        if (firstSpace == std::string::npos)
            continue;

        std::string key = curLine.substr(0, firstSpace);
        std::string value = curLine.substr(firstSpace + 1);

        if (key.empty() || value.empty())
            continue;
        metaData[key] = value;
    }
    return metaData;
}
std::string MetaFileHelper::GetMetaDataValue(const std::string& key) const
{
    auto metaData = GetMetaData();
    if (!metaData.contains(key))
        return "";
    return metaData[key];
}


void MetaFileHelper::SetMetaData(const std::unordered_map<std::string, std::string>& metaData)
{
    std::ofstream metaFile(buildMetaFile, std::ios::trunc);
    if (!metaFile)
        throw CoreException("Failed to open build meta file: " + buildMetaFile.string());

    for (const auto& [key, value] : metaData)
        metaFile << key << " " << value << '\n';
    
    if (!metaFile)
        throw CoreException("Failed to write build meta file: " + buildMetaFile.string());
}

void MetaFileHelper::SetMetaDataValue(const std::string& key, const std::string& value)
{
    auto metaData = GetMetaData();
    metaData[key] = value;
    SetMetaData(metaData);
}
