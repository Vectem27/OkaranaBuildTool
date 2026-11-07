#include "AppUnitCompiler.hpp"
#include "CompilationTypes.hpp"
#include "IBuildConfigManager.hpp"
#include "IModuleCompiler.hpp"
#include "IModuleManager.hpp"
#include "IUnitLinker.hpp"
#include "IUnitManager.hpp"
#include "ProjectDependencyScheduler.hpp"
#include "ProjectModuleDependencyHelper.hpp"

#include <filesystem>
#include <iostream>
#include <unordered_set>
#include <algorithm>

#define fs std::filesystem


#include <string_view>

bool MatchPath(std::string_view pattern, std::string_view path)
{
    std::string normalizedPattern(pattern);
    std::string normalizedPath(path);

    std::replace(normalizedPattern.begin(), normalizedPattern.end(), '\\', '/');
    std::replace(normalizedPath.begin(), normalizedPath.end(), '\\', '/');

    const auto match = [&](auto&& self, size_t p, size_t s) -> bool {
        if (p == normalizedPattern.size())
            return s == normalizedPath.size();

        if (normalizedPattern[p] == '*')
        {
            const bool recursive =
                p + 1 < normalizedPattern.size() &&
                normalizedPattern[p + 1] == '*';

            size_t next = p + (recursive ? 2 : 1);

            if (recursive && next < normalizedPattern.size() &&
                normalizedPattern[next] == '/')
            {
                ++next;

                if (self(self, next, s))
                    return true;
            }

            if (self(self, next, s))
                return true;

            for (size_t i = s; i < normalizedPath.size(); ++i)
            {
                if (!recursive && normalizedPath[i] == '/')
                    break;

                if (self(self, next, i + 1))
                    return true;
            }

            return false;
        }

        if (s == normalizedPath.size() ||
            normalizedPattern[p] != normalizedPath[s])
            return false;

        return self(self,   p + 1, s + 1);
    };

    auto res = match(match, 0, 0);
    return res;
}


AppUnitCompiler::AppUnitCompiler( 
        const OBT::IBuildConfigManager& configManager,
        const OBT::IModuleCompiler& modCompiler, const OBT::IModuleManager& modManager,
        const OBT::IUnitManager& unitManager, const OBT::IUnitLinker& linker, OBT::ProjectModuleDependencyHelper& moduleDependencyHelper)
    : configManager(configManager), modCompiler(modCompiler), modManager(modManager), unitManager(unitManager), 
      linker(linker), moduleDependencyHelper(moduleDependencyHelper)
{
}

void AppUnitCompiler::CompileUnit(const std::string& unitName)
{
    const OBT::UnitRules unitRules = unitManager.GetUnitRules(unitName);
    const OBT::UnitConfig unitConfig = configManager.GetUnitConfig(unitRules.unitType);

    const fs::path& buildOutput = unitRules.GetBuildDirectory();

    for(const auto& [modName, _] : unitRules.modules)
        CompileModule(unitRules.target, buildOutput, modName, unitConfig.buildType == OBT::UnitBuildType::SHARED);
    
    if (unitConfig.buildType == OBT::UnitBuildType::STATIC)
    {
        std::cout << "Finished" << std::endl;
        // Create a unit archive for static build
        return;
    }

    const fs::path moduleBuildOutputDir = buildOutput / MOD_REL_OUT_PATH;

    OBT::UnitLinkInfo linkInfo {
        .unitName = unitName,
        .outputDir = buildOutput,
        .target = {unitRules.target.system, unitRules.target.cpuArchitecture, unitRules.target.cpu, unitRules.target.environment},
        .optimisationLevelOverride = "Fast",
        .additionalLibraryDirs = {moduleBuildOutputDir / "lib" },
        .libGroups = {},
        .sharedLibs = {},
        .runPaths = {}, // TODO: Add run paths into BuildConfig.lua
        .toolchainOverride = unitRules.target.toolchain,
        .addDebugInfo = false,
        .linkType = OBT::LinkType::EXECUTABLE,
        .additionalInformation = {}
    };

    if (unitConfig.buildType == OBT::UnitBuildType::SHARED)
        linkInfo.linkType = OBT::LinkType::SHARED;
    
    auto  modInfos = moduleDependencyHelper.GetUnitModulesRecursiveInformations(unitName, false);

    OBT::ProjectDependencyScheduler modDependencyScheduler;
    std::unordered_set<std::string> modAddedUnits; // Used by the function only
    AddUnitStaticLibDeps(modAddedUnits, modDependencyScheduler, linkInfo.additionalLibraryDirs, unitName, true);


    linkInfo.additionalLibraryDirs.insert(linkInfo.additionalLibraryDirs.end(), modInfos.additionalLibraryPaths.begin(), modInfos.additionalLibraryPaths.end());
    linkInfo.sharedLibs.insert(linkInfo.sharedLibs.end(), modInfos.additionalSharedLibraries.begin(), modInfos.additionalSharedLibraries.end());

    auto libGroups = modDependencyScheduler.Schedule();

    OBT::ProjectDependencyScheduler unitDependencyScheduler;
    std::unordered_set<std::string> addedUnits;

    AddUnitLinkDeps(addedUnits, unitDependencyScheduler, unitName, true);

    for (const auto& libGrp : libGroups)
    {
        std::vector<std::pair<std::string, OBT::LibInfo>> newLibGroup;
        for (const auto& lib : libGrp)
        {
            bool bExportAll = false;
            std::filesystem::path directory;

            if (modManager.GetModuleNames().contains(lib))
                bExportAll = modManager.GetModuleRules(lib).bExportAll;
            else if (modInfos.additionalStaticLibraryInfos.contains(lib))
            {
                directory = modInfos.additionalStaticLibraryInfos[lib].libraryPath;
                bExportAll = modInfos.additionalStaticLibraryInfos[lib].bWholeLibrary;
            }

            newLibGroup.emplace_back(lib, OBT::LibInfo{bExportAll, directory});
        }
        linkInfo.libGroups.emplace_back(std::move(newLibGroup));
    }

    for (const auto& [name, value] : unitRules.target.targetProperties)
    {
        if (name == "OptimisationLevel")
            linkInfo.optimisationLevelOverride = value;
        else if (name == "AddDebugInfo")
            linkInfo.addDebugInfo = value == "true";
        else if (name == "AdditionalInformation")
            linkInfo.additionalInformation.emplace_back(name, value);
        else
            linkInfo.additionalInformation.emplace_back(name, value);
    }

    linker.LinkUnit(linkInfo);

    std::cout << "Finished" << std::endl;
}


void AppUnitCompiler::CompileModule(OBT::TargetInfo target,
    const fs::path& buildOutputDir, const std::string& modName, bool bCompileForSharedUnit)
{
    auto modInfos = moduleDependencyHelper.GetModuleRecursiveInformations(modName, true);

    const fs::path moduleBuildOutputDir = buildOutputDir / MOD_REL_OUT_PATH;
    
    if(!fs::exists(moduleBuildOutputDir))
        fs::create_directories(moduleBuildOutputDir);

    auto modRules = modManager.GetModuleRules(modName);
    OBT::ModuleCompilationInfo compInfo{
        .moduleName = modName,
        .outputDir = buildOutputDir,
        .libOutputDir = moduleBuildOutputDir / "lib",
        .objectOutputDir = moduleBuildOutputDir / "obj" / modName,
        .target = {target.system, target.cpuArchitecture, target.cpu, target.environment},
        .pchPath = modInfos.precompiledHeader.has_value() ? modInfos.precompiledHeader.value() : fs::path{},
        .filesToCompile = {},
        .languageStandardOverride = {},
        .optimisationLevelOverride = "Fast",
        .floatingPointModelOverride = "Strict",
        .includePaths = {modInfos.additionalIncludePaths.begin(), modInfos.additionalIncludePaths.end()},
        .systemIncludePaths = {}, // TODO
        .forcedIncludes = {},
        .definitions = {},
        .undefinitions = {modInfos.undefinitions.begin(), modInfos.undefinitions.end()},
        .additionalInformation = {},
        .moduleLangType = "C/CPP",
        .toolchainOverride = target.toolchain,
        .addDebugInfo = false,
        .bCompileForSharedUnit = bCompileForSharedUnit
    };

    for (const auto& [name, def] : modInfos.definitions)
        compInfo.definitions.emplace_back(name, def);

    for (const auto& codeDir : modRules.codeDirectories)
    {
        fs::path codeRoot = modRules.rootDir / codeDir;
        if (!fs::is_directory(codeRoot))
            continue;

        for (const auto& entry : fs::recursive_directory_iterator(codeRoot))
        {
            if (entry.is_regular_file())
            {
                auto path = entry.path();

                bool bIgnore = std::any_of(
                    modRules.fileToIgnore.begin(),
                    modRules.fileToIgnore.end(),
                    [&path](const std::string& pattern) {
                        return MatchPath(pattern, path.string());
                    });

                if (bIgnore)
                    continue;

                // TODO: Make this dynamic en extenssible
                if (path.extension() == ".c")
                    compInfo.filesToCompile.emplace_back(path, path.stem().string() + ".o", "C");
                else if (path.extension() == ".cpp")
                    compInfo.filesToCompile.emplace_back(path, path.stem().string() + ".o", "CPP");
            }
        }
    }

    for (const auto& [name, value] : target.targetProperties)
    {
        if (name == "CppStandard")
            compInfo.languageStandardOverride["CPP"] = value;
        else if (name == "CStandard")
            compInfo.languageStandardOverride["C"] = value;
        else if (name == "OptimisationLevel")
            compInfo.optimisationLevelOverride = value;
        else if (name == "FloatingPointModel")
            compInfo.floatingPointModelOverride = value;
        else if (name == "AddDebugInfo")
            compInfo.addDebugInfo = value == "true";
        else if (name == "AdditionalInformation")
            compInfo.additionalInformation.emplace_back(name, value);
        else
            compInfo.additionalInformation.emplace_back(name, value);
    }

    // TODO: Add optimisation option module overrides

    modCompiler.CompileModule(compInfo);
}


void AppUnitCompiler::AddModuleInclude(
    std::unordered_set<std::string>& addedModules, std::unordered_set<fs::path>& includes, 
    const std::string& modName, 
    bool bRecursive, bool bAddPrivate)
{
    if (addedModules.contains(modName))
        return;

    addedModules.insert(modName);

    auto modRules = modManager.GetModuleRules(modName);

    for (const auto& codeDir : modRules.codeDirectories)
    {
        fs::path codeRoot = modRules.rootDir / codeDir;
        if (!fs::exists(codeRoot))
            continue;

        for (const auto& incPath : modRules.publicIncludePaths)
        {
            if (!fs::exists(codeRoot / incPath))
                continue;
            includes.insert(codeRoot / incPath);
        }

        if (bAddPrivate)
        {
            for (const auto& incPath : modRules.privateIncludePaths)
            {
                if (!fs::exists(codeRoot / incPath))
                    continue;
                includes.insert(codeRoot / incPath);
            }
        }
    }


    for (const auto& modDep : modRules.publicDependencies)
        AddModuleInclude(addedModules, includes, modDep, bRecursive);

    if (!bAddPrivate)
        return;

    for (const auto& modDep : modRules.privateDependencies)
        AddModuleInclude(addedModules, includes, modDep, bRecursive);
}


void AppUnitCompiler::AddUnitLinkDeps(std::unordered_set<std::string>& addedUnits, OBT::ProjectDependencyScheduler& scheduler, const std::string& unitName, bool bIgnoreFirst)
{
    if (addedUnits.contains(unitName))
        return;

    addedUnits.insert(unitName);

    const auto unitRules = unitManager.GetUnitRules(unitName);
    const auto unitConfig = configManager.GetUnitConfig(unitRules.unitType);

    if (unitConfig.buildType == OBT::UnitBuildType::STATIC)
        return;

    if (!bIgnoreFirst)
        scheduler.AddNode(unitName);

    for (const auto& [depName, info] : unitRules.dependencyUnits)
    {
        if(!bIgnoreFirst)
            scheduler.AddDependency(unitName, depName);
        AddUnitLinkDeps(addedUnits, scheduler, depName);
    }
}

void AppUnitCompiler::AddUnitStaticLibDeps(
    std::unordered_set<std::string>& addedUnits, OBT::ProjectDependencyScheduler& scheduler, 
    std::vector<fs::path>& additionalLibraryDirs,
    const std::string& unitName, bool bIsFirst, bool bSharedUnit)
{
    if (addedUnits.contains(unitName))
        return;
    addedUnits.insert(unitName);

    auto unitRules = unitManager.GetUnitRules(unitName);
    auto unitConfig = configManager.GetUnitConfig(unitRules.unitType);

    if (!bIsFirst && unitConfig.buildType != OBT::UnitBuildType::STATIC)
    {
        if (unitConfig.buildType != OBT::UnitBuildType::SHARED)
            throw std::runtime_error("A dependency unit is neither STATIC or SHARED");
        scheduler.AddNode(unitName);
        additionalLibraryDirs.push_back(unitManager.GetUnitRules(unitName).GetBuildDirectory());
        bSharedUnit = true;
    }
    else if (!bIsFirst)
        additionalLibraryDirs.push_back(unitManager.GetUnitRules(unitName).GetBuildDirectory() / MOD_REL_OUT_PATH / "lib");

    auto unitModulesInfos = moduleDependencyHelper.GetUnitModulesRecursiveInformations(unitName, true);

    if (!bSharedUnit)
    {
        for (const auto& [modName, modInfo] : unitModulesInfos.modules)
        {
            scheduler.AddNode(modName);

            for (const auto& staticLib : modInfo.additionalStaticLibraries)
            {
                scheduler.AddNode(staticLib);
                scheduler.AddDependency(modName, staticLib);
            }

            for (const auto& modDep : modInfo.dependencies)
                scheduler.AddDependency(modName, modDep);
        }
    }
    
    for(const auto& [depName,_] : unitRules.dependencyUnits)
    {
        AddUnitStaticLibDeps(addedUnits, scheduler, additionalLibraryDirs, depName, false, bSharedUnit);
        
        if (configManager.GetUnitConfig(unitManager.GetUnitRules(depName).unitType).buildType == OBT::UnitBuildType::SHARED)
            scheduler.AddDependency(unitName, depName);
    }
}