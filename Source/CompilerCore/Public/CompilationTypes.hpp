#pragma once

#include <optional>
#include <string>
#include <unordered_map>
#include <vector>
#include <filesystem>

namespace OBT
{
    struct FileCompilationInfo
    {
        std::filesystem::path inputFilePath;
        std::filesystem::path outputFilePath;
        std::string language;
    };

    struct CompilationTargetInfo
    {
        std::string operatingSystem;
        std::string cpuArchitecture;
        std::string cpu;
    }
;
    struct ModuleCompilationInfo
    {
        std::filesystem::path output;

        CompilationTargetInfo target;

        std::optional<std::filesystem::path> pchPath;
        std::vector<FileCompilationInfo> filesToCompile;

        std::unordered_map<std::string, std::string> languageStandardOverride;
        std::string optimisationLevelOverride;
        std::string floatingPointModelOverride;

        std::vector<std::filesystem::path> includePaths;
        std::vector<std::filesystem::path> systemIncludePaths;
        std::vector<std::filesystem::path> forcedIncludes;

        std::vector<std::pair<std::string, std::string>> definitions;
        std::vector<std::pair<std::string, std::string>> undefinitions;

        std::vector<std::pair<std::string, std::string>> additionalInformation; // Key-value

        bool addDebugInfo;
        bool bCompileForSharedUnit;
    };
}