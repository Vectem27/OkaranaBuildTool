#pragma once

#include "IBuildConfigManager.hpp"

#include <functional>
#include <unordered_set>
#include <unordered_map>
#include <filesystem>
#include <string>
#include <optional>

namespace OBT
{
    class IBuildConfigManager;
    class IModuleManager;
    class IUnitManager;

    struct UnitRules;
    struct ModuleRules;

    class ProjectModuleDependencyHelper
    {
    public:
        ProjectModuleDependencyHelper(const OBT::IBuildConfigManager& configManager, 
            const OBT::IModuleManager& modManager,
            const OBT::IUnitManager& unitManager, bool bIncludeUnitTests
        ) : configManager(configManager), modManager(modManager), unitManager(unitManager), bIncludeUnitTests(bIncludeUnitTests) {}

        struct LibraryInformations
        {
            std::filesystem::path libraryPath;
            bool bWholeLibrary;
        };

        struct ModuleInformations
        {
            std::unordered_set<std::string> dependencies;
            std::string ownerUnit;
            UnitBuildType ownerUnitBuildType;

            std::unordered_set<std::string> additionalStaticLibraries;
        };


        struct ModuleRecursiveInformations
        {
            std::unordered_map<std::string, ModuleInformations> modules;


            std::unordered_set<std::filesystem::path> additionalIncludePaths;
            std::unordered_set<std::filesystem::path> systemIncludePaths;

            std::unordered_set<std::filesystem::path> additionalLibraryPaths;

            std::unordered_map<std::string, std::string> definitions;
            std::unordered_set<std::string> undefinitions;

            std::unordered_map<std::string, LibraryInformations> additionalStaticLibraryInfos;
            std::unordered_set<std::filesystem::path> additionalSharedLibraries;

            std::optional<std::filesystem::path> precompiledHeader;
        };

        ModuleRecursiveInformations GetUnitModulesRecursiveInformations(const std::string& unitName, bool bIgnoreDependencyUnits);

        ModuleRecursiveInformations GetModuleRecursiveInformations(const std::string& moduleName, bool bIncludePrivateForFirst = true);

        void CollectModuleRecursiveInformations(ModuleRecursiveInformations& outInfos, const std::string& moduleName, bool bIncludePrivateForFirst = false, 
            std::function<bool(const UnitConfig&, const UnitRules&, const ModuleRules&)> ignoreFunction = nullptr);

    private:
        const OBT::IBuildConfigManager& configManager;
        const OBT::IModuleManager& modManager;
        const OBT::IUnitManager& unitManager;
        bool bIncludeUnitTests;
    };
}