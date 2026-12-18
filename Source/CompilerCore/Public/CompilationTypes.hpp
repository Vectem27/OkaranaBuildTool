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
        std::filesystem::path outputFileName;
        std::string language;
    };

    struct CompilationTargetInfo
    {
        std::string operatingSystem;
        std::string cpuArchitecture;
        std::string cpu;
        std::string env;
    }
;
    struct ModuleCompilationInfo
    {
        std::string moduleName;
        std::filesystem::path outputDir;
        std::filesystem::path libOutputDir;
        std::filesystem::path objectOutputDir;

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
        std::vector<std::string> undefinitions;

        std::vector<std::pair<std::string, std::string>> additionalInformation; // Key-value

        std::string moduleLangType;
        std::string toolchainOverride;

        bool addDebugInfo;
        bool bCompileForSharedUnit;
    };

    enum class LinkType
    {
        SHARED,
        EXECUTABLE
    };

    struct LibInfo
    {
        bool bExportAll;
        std::filesystem::path directory;
    };
    struct UnitLinkInfo
    {
        std::string unitName;
        std::string outputName;
        std::filesystem::path outputDir;

        CompilationTargetInfo target;
        std::string optimisationLevelOverride;

        std::vector<std::filesystem::path> additionalLibraryDirs;
        std::vector<std::vector<std::pair<std::string, LibInfo>>> libGroups;
        std::vector<std::string> sharedLibs;

        std::vector<std::filesystem::path> runPaths;
        std::string toolchainOverride;

        bool addDebugInfo;
        LinkType linkType; 

        std::vector<std::pair<std::string, std::string>> additionalInformation; // Key-value

    };
}