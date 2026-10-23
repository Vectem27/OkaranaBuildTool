#pragma once

#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <filesystem>

namespace OBT
{
    struct ModuleRules
    {
        std::string name;

        std::string unitName;

        std::filesystem::path rootDir;
        std::vector<std::filesystem::path> codeDirectories;
        
        std::vector<std::string> publicIncludePaths;
        std::vector<std::string> privateIncludePaths;

        std::vector<std::string> publicDependencies;
        std::vector<std::string> privateDependencies;

        std::vector<std::string> fileToIgnore;

        std::vector<std::filesystem::path> additionalLibrariePaths;
        std::vector<std::string> librariesToLink;
        std::vector<std::string> sharedLibrariesToLink;

        std::vector<std::string> unDefinitions;
        std::unordered_map<std::string, std::string> definitions;

        bool bExportAll;
    };

    class IModuleManager
    {
    public:
        virtual ~IModuleManager() = default;

        virtual ModuleRules GetModuleRules(const std::string& moduleName) const = 0;
        virtual std::unordered_set<std::string> GetModuleNames() const = 0;
    };
}