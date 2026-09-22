#include "App.hpp"

#include <filesystem>
#include <iostream>
#include <memory>
#include <ostream>
#include <stdexcept>
#include <unordered_set>
#include <vector>

#include "CompilationTypes.hpp"
#include "IBuildConfigManager.hpp"
#include "IModuleCompiler.hpp"
#include "IModuleManager.hpp"
#include "IUnitLinker.hpp"
#include "LuaConfigReaderFactory.hpp"
#include "ProjectBuildConfigManager.hpp"
#include "ProjectDependencyScheduler.hpp"
#include "ProjectLuaModuleCompiler.hpp"
#include "ProjectLuaUnitLinker.hpp"
#include "ProjectUnitsManager.hpp"
#include "ProjectModuleManager.hpp"

#define fs std::filesystem

void AddModuleInclude(std::unordered_set<std::string>& addedModules, std::unordered_set<fs::path>& includes, const OBT::IModuleManager& moduleManager, const std::string& modName, bool bRecursive, bool addPrivate = false);

void CompileModule(
    OBT::IModuleCompiler& moduleCompiler,
    const OBT::ProjectModuleManager& moduleManager, /* const OBT::TargetManager& targetManager,*/ 
    const fs::path& buildOutputDir, const std::string& modName);

void App::Build(const AppBuildData& buildData)
{
    std::cout << "=====================================================\n\n" << std::flush;

    std::cout << "Build Start\n";

    std::cout << "Config file path: " << buildData.configFile << '\n';
    std::cout << "Projet root: " << buildData.rootPath << '\n';
    std::cout << "Unit name: " << buildData.unitName << '\n';
    std::cout << "Target: " << buildData.target << '\n';

    std::cout << "Dependancies : \n";
    for (const auto& [root, unit, unitType,target] : buildData.dependencies)
        std::cout << "Dependancy{Root: " << root << ", UnitName: " << unit << ", UnitType: " << unitType << ", Target: " << target << "}\n";

    std::cout << "\n=====================================================\n\n" << std::flush;

    OBT::LuaConfigReaderFactory luaConfigReaderFactory = OBT::LuaConfigReaderFactory();

    OBT::ProjectBuildConfigManager buildconfigManager(luaConfigReaderFactory, buildData.configFile);

    std::optional<OBT::TargetConfig> targetConfig = buildconfigManager.GetUnitConfig(buildData.unitType).targetConfig;
    if (!targetConfig.has_value())
        throw std::runtime_error("Target config doesn't exist for : " + buildData.unitType);

    fs::path targetFile = targetConfig.value().GetRealTargetRulesFilePath(buildData.target);

    OBT::ManagerUnitInfo mainUnitInfo{
        .unitName = buildData.unitName,
        .unitType = buildData.unitType,
        .targetFilePath = buildData.rootPath / targetFile,
        .unitRootPath = buildData.rootPath
    };
    OBT::ProjectUnitsManager unitManager(buildData.configFile, buildconfigManager, luaConfigReaderFactory, mainUnitInfo);

    for(const auto& depData : buildData.dependencies)
    {
        OBT::TargetConfig targetConfig = buildconfigManager.GetUnitConfig(depData.unitType).targetConfig.value();
        fs::path targetFile = targetConfig.GetRealTargetRulesFilePath(depData.target);

        OBT::ManagerUnitInfo depUnitInfo{
            .unitName = depData.unitName,
            .unitType = depData.unitType,
            .targetFilePath = targetFile,
            .unitRootPath = depData.rootPath
        };
        unitManager.AddDependencyUnit(depUnitInfo);
    }   

    if(!unitManager.Process())
        throw std::runtime_error("Unknown unit manager processing error : Processing failed");

    OBT::ProjectModuleManager moduleManager(mainUnitInfo.unitName, luaConfigReaderFactory, buildconfigManager, unitManager, std::vector<fs::path>({buildData.configFile}));
    

    auto modCompiler = std::make_unique<OBT::ProjectLuaModuleCompiler>();

    auto mainUnitRules = unitManager.GetMainUnitRules();

    auto mainUnitConfig = buildconfigManager.GetUnitConfig(buildData.unitType);

    const fs::path buildOutput = buildData.rootPath / mainUnitConfig.GetRealBuildDir("TestTarget") / "Linux";
    const fs::path moduleBuildOutputDir = buildOutput / "ModuleLibs";
    if(!fs::exists(moduleBuildOutputDir))
        fs::create_directories(moduleBuildOutputDir);

    for(const auto& [modName, _] : mainUnitRules.modules)
        CompileModule(*modCompiler, moduleManager, moduleBuildOutputDir, modName);   



    OBT::UnitLinkInfo linkInfo {
        .unitName = mainUnitInfo.unitName,
        .outputDir = buildOutput,
        .target = {"Linux", "X86_64", ""},
        .optimisationLevelOverride = "Fast",
        .additionalLibraryDirs = {moduleBuildOutputDir / "lib" },
        .libGroups = {},
        .sharedLibs = {},
        .runPaths = {},
        .addDebugInfo = true,
        .linkType = OBT::LinkType::EXECUTABLE,
        .additionalInformation = {}
    };

    OBT::ProjectDependencyScheduler modDependencyScheduler;

    for(const auto& [modName, _] : mainUnitRules.modules)
    {
        modDependencyScheduler.AddNode(modName);
        auto modRules = moduleManager.GetModuleRules(modName);
        for (const auto& modDep : modRules.publicDependencies)
            modDependencyScheduler.AddDependency(modName, modDep);
        for (const auto& modDep : modRules.privateDependencies)
            modDependencyScheduler.AddDependency(modName, modDep);
    }

    linkInfo.libGroups = modDependencyScheduler.Schedule();

    // Do the same for the main unit sub units

    std::unique_ptr<OBT::IUnitLinker> linker = std::make_unique<OBT::ProjectLuaUnitLinker>();
    linker->LinkUnit(linkInfo);

    std::cout << "Finished" << std::endl;
}

void CompileModule(
    OBT::IModuleCompiler& moduleCompiler,
    const OBT::ProjectModuleManager& moduleManager, /* const OBT::TargetManager& targetManager,*/ 
    const fs::path& buildOutputDir, const std::string& modName)
{

    auto modRules = moduleManager.GetModuleRules(modName);
    OBT::ModuleCompilationInfo compInfo{
        .moduleName = modName,
        .outputDir = buildOutputDir / "lib",
        .target = {"Linux", "X86_64", ""},
        .pchPath = {},
        .filesToCompile = {},
        .languageStandardOverride = {},
        .optimisationLevelOverride = "Fast",
        .floatingPointModelOverride = "Strict",
        .includePaths = {},
        .systemIncludePaths = {},
        .forcedIncludes = {},
        .definitions = {},
        .undefinitions = {},
        .additionalInformation = {},
        .addDebugInfo = true,
        .bCompileForSharedUnit = false
    };

    fs::path codeRoot = modRules.rootDir / modRules.codeDir;
    if (!fs::is_directory(codeRoot))
        return;

    for (const auto& entry : fs::recursive_directory_iterator(codeRoot))
    {
        if (entry.is_regular_file())
        {
            auto path = entry.path();
            if (path.extension() == ".c")
                compInfo.filesToCompile.emplace_back(path, buildOutputDir / "obj" / modName / (std::string(path.stem()) + ".o"), "C");
            else if (path.extension() == ".cpp")
                compInfo.filesToCompile.emplace_back(path, buildOutputDir / "obj" / modName / (std::string(path.stem()) + ".o"), "C");
        }
    }

    std::unordered_set<std::string> addedModules;
    std::unordered_set<fs::path> includes;

    AddModuleInclude(addedModules, includes, moduleManager, modName, true, true);

    compInfo.includePaths = std::vector<fs::path>(includes.begin(), includes.end());


    compInfo.languageStandardOverride["C"] = "C23";
    compInfo.languageStandardOverride["CPP"] = "CPP20";


    moduleCompiler.CompileModule(compInfo);
}


void AddModuleInclude(
    std::unordered_set<std::string>& addedModules, std::unordered_set<fs::path>& includes, 
    const OBT::IModuleManager& moduleManager, const std::string& modName, 
    bool bRecursive, bool bAddPrivate)
{
    if (addedModules.contains(modName))
        return;

    addedModules.insert(modName);

    auto modRules = moduleManager.GetModuleRules(modName);
    fs::path codeRoot = modRules.rootDir / modRules.codeDir;

    for (const auto& incPath : modRules.publicIncludePaths)
        includes.insert(codeRoot / incPath);

    if (bAddPrivate)
    {
        for (const auto& incPath : modRules.privateIncludePaths)
            includes.insert(codeRoot / incPath);
    }

    for (const auto& modDep : modRules.publicDependencies)
        AddModuleInclude(addedModules, includes, moduleManager, modDep, bRecursive);

    if (!bAddPrivate)
        return;

    for (const auto& modDep : modRules.privateDependencies)
        AddModuleInclude(addedModules, includes, moduleManager, modDep, bRecursive);
}
