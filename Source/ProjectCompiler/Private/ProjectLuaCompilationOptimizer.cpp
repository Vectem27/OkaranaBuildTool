#include "ProjectLuaCompilationOptimizer.hpp"

#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <unordered_map>
#include "CompilationException.hpp"
#include "picosha2.hpp"

#define fs std::filesystem

using namespace OBT;

static int64_t GetFileModificationTime(const fs::path& filePath)
{
    return fs::last_write_time(filePath).time_since_epoch().count();
}

bool ProjectLuaCompilationOptimizer::IsFileUpToDate(const FileOptInfo& fileInfo) const
{
    if (!fs::is_regular_file(fileInfo.inFile) || !fs::is_regular_file(fileInfo.outFile))
        return false;

    const fs::path metaFile = fileInfo.outFile.string() + ".meta";

    std::ifstream file(metaFile);
    if (!file)
        return false;

    std::string curLine;

    std::unordered_map<std::filesystem::path, std::pair<std::string, int64_t>> depHashes;

    bool bFileValid = false;
    bool bHashValid = false;
    bool bOptionsValid = false;

    while (std::getline(file, curLine)) 
    {
        if (curLine.substr(0, 4) == "DEPS")
        {
            std::istringstream iss(curLine.substr(5));
            std::string depFile;
            std::string depHash;
            uint64_t depTime;
            iss >> depFile >> depHash >> depTime;
            depHashes[depFile] = {depHash, depTime};
            continue;
        }

        if (curLine.substr(0, 4) == "FILE" && curLine.substr(5) != fileInfo.inFile)
            return false;
        else if (curLine.substr(0, 4) == "FILE")
        {
            bFileValid = true;
            continue;
        }

        if (!bHashValid && curLine.substr(0, 4) == "TIME" && curLine.substr(5) != std::to_string(GetFileModificationTime(fileInfo.inFile)))
            return false;
        else if (!bHashValid && curLine.substr(0, 4) == "TIME")
        {
            bHashValid = true;
            continue;
        }

        if (!bHashValid && curLine.substr(0, 4) == "HASH" && curLine.substr(5) != GetFileHash(fileInfo.inFile))
            return false;
        else if (!bHashValid && curLine.substr(0, 4) == "HASH")
        {
            bHashValid = true;
            continue;
        }

        if (curLine.substr(0, 4) == "OPTS" && curLine.substr(5) != fileInfo.compileOptions)
        {
            if (curLine.substr(0, 4) != "OPTS" )
                continue;

            // Check for othe option order

            auto SplitOptions = [](const std::string& options)
            {
                std::istringstream stream(options);
                std::vector<std::string> result;
                std::string option;

                while (stream >> option)
                    result.push_back(option);

                std::sort(result.begin(), result.end());
                return result;
            };

            if (SplitOptions(curLine.substr(5)) != SplitOptions(fileInfo.compileOptions))
                return false;

            bOptionsValid = true;
            continue;
        }
        else if (curLine.substr(0, 4) == "OPTS")
        {
            bOptionsValid = true;
            continue;
        }
        
    }

    if (!bFileValid || !bHashValid || ! bOptionsValid)
        return false;

    for (const auto& [depFile, depHash] : depHashes)
    {
        if (!fs::exists(depFile))
            return false;

        if (depHash.second == GetFileModificationTime(depFile)) // Check time before hash to optimise performance
            continue;

        if (depHash.first != GetFileHash(depFile))
            return false;
    }

    return true;
}

void ProjectLuaCompilationOptimizer::UpdateFile(const FileOptInfo& fileInfo)
{
    const fs::path metaPath = fileInfo.outFile.string() + ".meta";
    std::vector<fs::path> depMetaPaths;

    std::ofstream metaFile(metaPath);
    if (!metaFile)
        throw CompilationException("Failed to open : " + metaPath.string());

    metaFile << "FILE " << fileInfo.inFile.string() << '\n'; 
    metaFile << "TIME " << GetFileModificationTime(fileInfo.inFile) << '\n'; 
    metaFile << "HASH " << GetFileHash(fileInfo.inFile) << '\n'; 
    metaFile << "OPTS " << fileInfo.compileOptions << '\n';

    for (const auto& depPath : fileInfo.dependencies)
        metaFile << "DEPS " << depPath.string()  << " " << GetFileHash(depPath) << " " << GetFileModificationTime(depPath) << '\n'; 
}

std::string ProjectLuaCompilationOptimizer::GetFileHash(const std::filesystem::path& filePath) const
{
    std::ifstream file(filePath, std::ios::binary);

    if (!file)
        throw CompilationException("Unable to open file : " + filePath.string());
    std::vector<unsigned char> hash(picosha2::k_digest_size);
    picosha2::hash256(file, hash.begin(), hash.end());

    return picosha2::bytes_to_hex_string(hash.begin(), hash.end());
}

std::string ProjectLuaCompilationOptimizer::GetCachedFileHash(const std::filesystem::path& metaFile) const
{
    std::ifstream file(metaFile);
    std::string curLine;

    while (std::getline(file, curLine)) 
    {
        if (curLine.substr(0, 4) == "HASH")
            return curLine.substr(5);
    }

    return "";
}
