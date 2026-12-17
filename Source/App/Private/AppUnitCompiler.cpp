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
#include <cctype>
#include <string>
#include <unordered_set>
#include <unordered_map>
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

OBT::UnitLinkInfo AppUnitCompiler::CreateLinkInfo(const std::string& unitName, OBT::LinkType linkType, 
    std::filesystem::path buildOutput,
    OBT::ProjectModuleDependencyHelper::ModuleRecursiveInformations modInfos, bool bRemoveUnusedModules)
{
    const auto unitRules = unitManager.GetUnitRules(unitName);
    const auto unitConfig = unitRules.target;

    OBT::UnitLinkInfo linkInfo {
        .unitName = unitName,
        .outputName = unitName,
        .outputDir = buildOutput,
        .target = {unitRules.target.system, unitRules.target.cpuArchitecture, unitRules.target.cpu, unitRules.target.environment},
        .optimisationLevelOverride = "Fast",
        .additionalLibraryDirs = {},
        .libGroups = {},
        .runPaths = {}, // TODO: Add run paths into BuildConfig.lua
        .toolchainOverride = unitRules.target.toolchain,
        .addDebugInfo = false,
        .linkType = linkType,
        .additionalInformation = {}
    };

    OBT::ProjectDependencyScheduler modDependencyScheduler;
    std::unordered_set<std::string> modAddedUnits; // Used by the function only
    AddUnitStaticLibDeps(modAddedUnits, modDependencyScheduler, linkInfo.additionalLibraryDirs, unitName, true);
    if (bRemoveUnusedModules)
    {
        std::unordered_set<std::string> usedModules;

        for (const auto& [mod, modInfo] : modInfos.modules)
        {
            usedModules.insert(mod);
            usedModules.insert(modInfo.dependencies.begin(), modInfo.dependencies.end());
        }

        for (const auto& mod : modDependencyScheduler.GetNodes())
        {
            if (!usedModules.contains(mod))
                modDependencyScheduler.RemoveNode(mod);
        }
    }

    linkInfo.additionalLibraryDirs.insert(linkInfo.additionalLibraryDirs.end(), modInfos.additionalLibraryPaths.begin(), modInfos.additionalLibraryPaths.end());

    auto libGroups = modDependencyScheduler.Schedule();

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
        else
            linkInfo.additionalInformation.emplace_back(name, value);
    }

    return linkInfo;
}

void AppUnitCompiler::CompileUnit(const std::string& unitName)
{
    const OBT::UnitRules unitRules = unitManager.GetUnitRules(unitName);
    const OBT::UnitConfig unitConfig = configManager.GetUnitConfig(unitRules.unitType);

    const fs::path& buildOutput = unitRules.GetBuildDirectory();

    for(const auto& [modName, modInfo] : unitRules.modules)
    {
        if (modInfo.moduleType == OBT::ModuleType::REGULAR)
            CompileModule(unitRules.target, buildOutput, modName, unitConfig.buildType == OBT::UnitBuildType::SHARED);
    }
    
    if (unitConfig.buildType == OBT::UnitBuildType::STATIC)
    {
        std::cout << "Finished" << std::endl;
        return;
    }

    const auto modInfos = moduleDependencyHelper.GetUnitModulesRecursiveInformations(unitName, false);
    OBT::UnitLinkInfo linkInfo = CreateLinkInfo(
        unitName, 
        unitConfig.buildType == OBT::UnitBuildType::SHARED ? OBT::LinkType::SHARED : OBT::LinkType::EXECUTABLE, 
        buildOutput,
        modInfos);
    
    linker.LinkUnit(linkInfo);
    CopyRuntimeDependencies(unitName, buildOutput, modInfos);

    std::cout << "Finished" << std::endl;
}

void AppUnitCompiler::CompileUnitTest(const std::string& unitName, const std::string& testModuleName)
{
    OBT::UnitRules unitRules = unitManager.GetUnitRules(unitName);
    const OBT::UnitConfig unitConfig = configManager.GetUnitConfig(unitRules.unitType);

    const fs::path& buildOutput = unitRules.GetTestBuildDirectory();
    if (!fs::exists(buildOutput))
        fs::create_directories(buildOutput);

    auto testModuleInfos = moduleDependencyHelper.GetModuleRecursiveInformations(testModuleName, true);

    for (const auto& [modName, modInfo] : testModuleInfos.modules)
    {
        const auto modType = unitRules.modules[modName].moduleType;

        if (modType == OBT::ModuleType::TEST || modType == OBT::ModuleType::EXECUTABLE_TEST)
            CompileModule(unitRules.target, buildOutput, modName, false);
    }

    bool bRemoveUnusedModules = true;
    OBT::UnitLinkInfo linkInfo = CreateLinkInfo(unitName, OBT::LinkType::EXECUTABLE, buildOutput, testModuleInfos, bRemoveUnusedModules);

    linkInfo.additionalLibraryDirs.push_back(buildOutput / MOD_REL_OUT_PATH / "lib");
    linkInfo.outputName = testModuleName;

    linker.LinkUnit(linkInfo);
    CopyRuntimeDependencies(unitName, buildOutput, testModuleInfos);

    std::cout << "Finished" << std::endl;
}

void AppUnitCompiler::CopyRuntimeDependencies(
    const std::string& unitName,
    const std::filesystem::path& buildOutput,
    const OBT::ProjectModuleDependencyHelper::ModuleRecursiveInformations& modInfos)
{
    std::unordered_set<fs::path> runtimeLibraries = modInfos.additionalSharedLibraries;
    std::unordered_set<std::string> visitedUnits;

    const auto collectUnitSharedLibraries = [&](auto&& self, const std::string& currentUnit) -> void
    {
        if (!visitedUnits.insert(currentUnit).second)
            return;

        const OBT::UnitRules currentRules = unitManager.GetUnitRules(currentUnit);
        const OBT::UnitConfig currentConfig = configManager.GetUnitConfig(currentRules.unitType);
        const auto currentModuleInfos =
            moduleDependencyHelper.GetUnitModulesRecursiveInformations(currentUnit, true);
        runtimeLibraries.insert(
            currentModuleInfos.additionalSharedLibraries.begin(),
            currentModuleInfos.additionalSharedLibraries.end());

        if (currentConfig.buildType == OBT::UnitBuildType::SHARED)
        {
            std::string system = currentRules.target.system;
            std::transform(system.begin(), system.end(), system.begin(),
                [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
            fs::path outputName;
            if (system == "windows")
                outputName = currentUnit + ".dll";
            else if (system == "linux")
                outputName = "lib" + currentUnit + ".so";
            else if (system == "darwin" || system == "mac" || system == "macos")
                outputName = "lib" + currentUnit + ".dylib";
            else
                throw std::runtime_error("Unsupported target system for shared unit '" + currentUnit + "'");

            const fs::path sharedLibrary = currentRules.GetBuildDirectory() / outputName;
            if (!fs::is_regular_file(sharedLibrary))
                throw std::runtime_error(
                    "Shared unit '" + currentUnit + "' has no runtime library at '" +
                    sharedLibrary.string() + "'");

            for (const auto& entry : fs::directory_iterator(currentRules.GetBuildDirectory()))
            {
                if (!entry.is_regular_file())
                    continue;

                const std::string fileName = entry.path().filename().string();
                if (entry.path().extension() == ".dll" ||
                    entry.path().extension() == ".dylib" ||
                    entry.path().extension() == ".so" ||
                    fileName.find(".so.") != std::string::npos)
                {
                    runtimeLibraries.insert(entry.path());
                }
            }
        }

        for (const auto& [dependencyName, dependencyInfo] : currentRules.dependencyUnits)
            self(self, dependencyName);
    };

    const OBT::UnitRules unitRules = unitManager.GetUnitRules(unitName);
    for (const auto& [dependencyName, dependencyInfo] : unitRules.dependencyUnits)
        collectUnitSharedLibraries(collectUnitSharedLibraries, dependencyName);

    std::unordered_map<fs::path, fs::path> destinations;
    for (const auto& runtimeLibrary : runtimeLibraries)
    {
        if (!fs::is_regular_file(runtimeLibrary))
            throw std::runtime_error("Runtime library not found: " + runtimeLibrary.string());

        const fs::path destination = buildOutput / runtimeLibrary.filename();
        const fs::path source = fs::weakly_canonical(runtimeLibrary);
        const auto [it, inserted] = destinations.emplace(destination, source);
        if (!inserted && fs::weakly_canonical(it->second) != source)
        {
            throw std::runtime_error(
                "Runtime library name collision for '" + runtimeLibrary.filename().string() + "': '" +
                it->second.string() + "' and '" + runtimeLibrary.string() + "'");
        }
    }

    if (!fs::exists(buildOutput))
        fs::create_directories(buildOutput);

    for (const auto& [destination, source] : destinations)
    {
        if (fs::weakly_canonical(destination) == source)
            continue;
        fs::copy_file(source, destination, fs::copy_options::overwrite_existing);
    }
}


void AppUnitCompiler::CompileModule(OBT::TargetInfo target,
    const fs::path& buildOutputDir, const std::string& modName, bool bCompileForSharedUnit)
{
    const OBT::UnitRules unitRules = unitManager.GetUnitRules(modManager.GetModuleRules(modName).unitName);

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
    for (const auto& [name, def] : unitRules.definitions)
        compInfo.definitions.emplace_back(name, def);

    compInfo.undefinitions.insert(compInfo.undefinitions.end(), unitRules.undefinitions.begin(), unitRules.undefinitions.end());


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

                // TODO: Make this dynamic and extensible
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
        else
            compInfo.additionalInformation.emplace_back(name, value);
    }

    // TODO: Add optimisation option module overrides

    modCompiler.CompileModule(compInfo);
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

    const fs::path moduleBuildOutputDir = unitManager.GetUnitRules(unitName).GetBuildDirectory() / MOD_REL_OUT_PATH;

    if (!bIsFirst && unitConfig.buildType != OBT::UnitBuildType::STATIC)
    {
        if (unitConfig.buildType != OBT::UnitBuildType::SHARED)
            throw std::runtime_error("A dependency unit is neither STATIC or SHARED");
        scheduler.AddNode(unitName);
        additionalLibraryDirs.push_back(unitManager.GetUnitRules(unitName).GetBuildDirectory());
        bSharedUnit = true;
    }
    else // Add the module build output directory for static libraries and the main unit
        additionalLibraryDirs.push_back(moduleBuildOutputDir / "lib");
    
    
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