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

    void ProjectModuleDependencyHelper::CollectModuleRecursiveInformations(
        ModuleRecursiveInformations& outInfos, const std::string& moduleName, bool bIncludePrivateForFirst)
    {
        if (outInfos.modules.contains(moduleName))
            return;

        ModuleRules modRules = modManager.GetModuleRules(moduleName);
        std::string unitName = modRules.unitName;
        UnitRules unitRules = unitManager.GetUnitRules(unitName);
        UnitConfig unitConfig = configManager.GetUnitConfig(unitRules.unitType);

        std::filesystem::path modRootDir = modRules.rootDir;
        std::vector<std::filesystem::path> modSourceDirs;
        for (const auto& codeDir : modRules.codeDirectories)
            modSourceDirs.push_back(modRootDir / codeDir);

        // Start fetching module information

        ModuleInformations modInfos;
        modInfos.includedDependencies.insert(modRules.publicDependencies.begin(), modRules.publicDependencies.end());

        if (bIncludePrivateForFirst)
            modInfos.includedDependencies.insert(modRules.privateDependencies.begin(), modRules.privateDependencies.end());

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

        outInfos.definitions.insert(modRules.definitions.begin(), modRules.definitions.end());
        outInfos.undefinitions.insert(modRules.undefinitions.begin(), modRules.undefinitions.end()); 
        // TODO: Separate public definitions from private ones

        outInfos.additionalLibraryPaths.insert(modRules.additionalLibrariesPaths.begin(), modRules.additionalLibrariesPaths.end());

        for (const auto& lib : modRules.librariesToLink)
            outInfos.additionalLibraries[lib] = { .libraryPath = "", .bWholeLibrary = false, .bShared = false };

        for (const auto& lib : modRules.sharedLibrariesToLink)
            outInfos.additionalLibraries[lib] = { .libraryPath = "", .bWholeLibrary = false, .bShared = true };

        for (const auto& modDep : modRules.publicDependencies)
            CollectModuleRecursiveInformations(outInfos, modDep);

        if (!bIncludePrivateForFirst)
            return;

        for (const auto& modDep : modRules.privateDependencies)
            CollectModuleRecursiveInformations(outInfos, modDep);
    }
    

}