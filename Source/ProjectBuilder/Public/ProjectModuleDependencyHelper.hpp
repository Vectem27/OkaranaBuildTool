#pragma once

#include <unordered_set>
#include <unordered_map>
#include <filesystem>
#include <string>
#include <vector>
#include <optional>

namespace OBT
{
    class IBuildConfigManager;
    class IModuleManager;
    class IUnitManager;

    class ProjectModuleDependencyHelper
    {
    public:
        ProjectModuleDependencyHelper(const OBT::IBuildConfigManager& configManager, 
            const OBT::IModuleManager& modManager,
            const OBT::IUnitManager& unitManager
        ) : configManager(configManager), modManager(modManager), unitManager(unitManager) {}

        struct ModuleInformations
        {
            std::unordered_set<std::string> includedDependencies;
        };

        struct LibraryInformations
        {
            std::filesystem::path libraryPath;
            bool bWholeLibrary;
            bool bShared;
        };

        struct ModuleRecursiveInformations
        {
            std::unordered_map<std::string, ModuleInformations> modules;


            std::unordered_set<std::filesystem::path> additionalIncludePaths;
            std::unordered_set<std::filesystem::path> systemIncludePaths;

            std::unordered_map<std::string, std::string> definitions;
            std::unordered_set<std::string> undefinitions;

            std::unordered_set<std::filesystem::path> additionalLibraryPaths;
            std::unordered_map<std::string, LibraryInformations> additionalLibraries;

            std::optional<std::filesystem::path> precompiledHeader;
        };

        ModuleRecursiveInformations GetModuleRecursiveInformations(const std::string& moduleName, bool bIncludePrivateForFirst = true);

        void CollectModuleRecursiveInformations(ModuleRecursiveInformations& outInfos, const std::string& moduleName, bool bIncludePrivateForFirst = false);

    private:
        const OBT::IBuildConfigManager& configManager;
        const OBT::IModuleManager& modManager;
        const OBT::IUnitManager& unitManager;
    };
}