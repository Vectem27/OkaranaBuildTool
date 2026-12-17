#include "ProjectModuleDependencyHelper.hpp"

#include "IModuleManager.hpp"
#include "IBuildConfigManager.hpp"
#include "IUnitManager.hpp"

namespace OBT
{
    ProjectModuleDependencyHelper::ModuleRecursiveInformations ProjectModuleDependencyHelper::GetModuleRecursiveInformations(
        const std::string& moduleName, bool bIncludePrivateForFirst)
    {
        ModuleRecursiveInformations result;
        CollectModuleRecursiveInformations(result, moduleName, bIncludePrivateForFirst);
        return result;
    }

    ProjectModuleDependencyHelper::ModuleRecursiveInformations ProjectModuleDependencyHelper::GetUnitModulesRecursiveInformations(
        const std::string& unitName, bool bIgnoreDependencyUnits)
    {
        ModuleRecursiveInformations result;
        UnitRules unitRules = unitManager.GetUnitRules(unitName);
        
        for (const auto& [modName, modInfo] : unitRules.modules)
        {
            if (!bIncludeUnitTests && modInfo.moduleType != OBT::ModuleType::REGULAR)
                continue;

            CollectModuleRecursiveInformations(result, modName, true, 
                [&](const UnitConfig&, const UnitRules& unitRules, const ModuleRules&){ 
                    return unitRules.name != unitName && bIgnoreDependencyUnits;
                });
        }

        return result;
    }


    void ProjectModuleDependencyHelper::CollectModuleRecursiveInformations(
        ModuleRecursiveInformations& outInfos, const std::string& moduleName, bool bIncludePrivateForFirst,
        std::function<bool(const UnitConfig&, const UnitRules&, const ModuleRules&)> ignoreFunction)
    {
        if (outInfos.modules.contains(moduleName))
            return;

        ModuleRules modRules = modManager.GetModuleRules(moduleName);
        std::string unitName = modRules.unitName;
        UnitRules unitRules = unitManager.GetUnitRules(unitName);
        UnitConfig unitConfig = configManager.GetUnitConfig(unitRules.unitType);

        if (ignoreFunction && ignoreFunction(unitConfig, unitRules, modRules))
            return;

        std::filesystem::path modRootDir = modRules.rootDir;
        std::vector<std::filesystem::path> modSourceDirs;
        for (const auto& codeDir : modRules.codeDirectories)
            modSourceDirs.push_back(modRootDir / codeDir);

        // Start fetching module information

        ModuleInformations modInfos;
        modInfos.ownerUnit = unitName;
        modInfos.ownerUnitBuildType = unitConfig.buildType;
        modInfos.dependencies.insert(modRules.publicDependencies.begin(), modRules.publicDependencies.end());
        modInfos.dependencies.insert(modRules.privateDependencies.begin(), modRules.privateDependencies.end());


        for (const auto& lib : modRules.librariesToLink) // TODO: separate public and private additional libraries
        {
            modInfos.additionalStaticLibraries.insert(lib);

            bool bWholeLibrary = modRules.bExportAll; 

            if (outInfos.additionalStaticLibraryInfos.contains(lib))
                bWholeLibrary = bWholeLibrary || outInfos.additionalStaticLibraryInfos[lib].bWholeLibrary;
            outInfos.additionalStaticLibraryInfos[lib] = { .libraryPath = "", .bWholeLibrary = bWholeLibrary };
        }

        outInfos.modules[moduleName] = modInfos;

        // Collect additional include paths from the module's source directories
        for (const auto& codeDir : modSourceDirs)
        {
            for (const auto& incPath : modRules.publicIncludePaths)
            {
                const auto& path = codeDir / incPath;
                if (std::filesystem::is_directory(path))
                    outInfos.additionalIncludePaths.insert(path);
            }

            if (!bIncludePrivateForFirst)
                continue;

            for (const auto& incPath : modRules.privateIncludePaths)
            {
                const auto& path = codeDir / incPath;
                if (std::filesystem::is_directory(path))
                    outInfos.additionalIncludePaths.insert(path);
            }
            
        }

        outInfos.definitions.insert(modRules.publicDefinitions.begin(), modRules.publicDefinitions.end());
        if (bIncludePrivateForFirst)
            outInfos.definitions.insert(modRules.privateDefinitions.begin(), modRules.privateDefinitions.end());
        
        outInfos.undefinitions.insert(modRules.publicUndefinitions.begin(), modRules.publicUndefinitions.end());
        if (bIncludePrivateForFirst)
            outInfos.undefinitions.insert(modRules.privateUndefinitions.begin(), modRules.privateUndefinitions.end());

        outInfos.additionalLibraryPaths.insert(modRules.additionalLibrariesPaths.begin(), modRules.additionalLibrariesPaths.end());

        outInfos.additionalSharedLibraries.insert(modRules.sharedLibrariesToCopy.begin(), modRules.sharedLibrariesToCopy.end());

        for (const auto& modDep : modRules.publicDependencies)
            CollectModuleRecursiveInformations(outInfos, modDep, false, ignoreFunction);

        if (!bIncludePrivateForFirst)
            return;

        for (const auto& modDep : modRules.privateDependencies)
            CollectModuleRecursiveInformations(outInfos, modDep, false, ignoreFunction);
    }
    

}