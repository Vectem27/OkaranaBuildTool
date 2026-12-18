#include "App.hpp"

#include <filesystem>
#include <iostream>
#include <memory>
#include <ostream>
#include <stdexcept>
#include <unordered_set>
#include <vector>

#include "AppUnitCompiler.hpp"
#include "CompileCommandManager.hpp"
#include "FileHelper.hpp"
#include "IBuildConfigManager.hpp"
#include "IUnitManager.hpp"
#include "LuaConfigReaderFactory.hpp"
#include "ProjectBuildConfigManager.hpp"
#include "ProjectLuaModuleCompiler.hpp"
#include "ProjectLuaUnitLinker.hpp"
#include "ProjectModuleDependencyHelper.hpp"
#include "ProjectUnitsManager.hpp"
#include "ProjectModuleManager.hpp"
#include "ConfigField.hpp"

#define fs std::filesystem


void App::Build(const AppBuildData& buildData)
{    
    std::cout << "=====================================================\n\n" << std::flush;

    if (buildData.bCompileUnitTests)
        std::cout << "Unit tests build Start\n";
    else
        std::cout << "Build Start\n";

    std::cout << "Config file path: " << buildData.configFile << '\n';
    std::cout << "Projet root: " << buildData.rootPath << '\n';
    std::cout << "Unit name: " << buildData.unitName << '\n';
    std::cout << "Target: " << buildData.target << '\n';

    std::cout << "Dependancies : \n";
    for (const auto& [root, unit, unitType,target] : buildData.dependencies)
        std::cout << "Dependancy{Root: " << root << ", UnitName: " << unit << ", UnitType: " << unitType << ", Target: " << target << "}\n";

    std::cout << "\n=====================================================\n\n" << std::flush;

    std::unique_ptr<OBT::LuaConfigReaderFactory> luaConfigReaderFactory = std::make_unique<OBT::LuaConfigReaderFactory>();

    luaConfigReaderFactory->AddFieldsToAddByDefault("OBT_VERSION", OBT::ConfigField((uint8_t)OBT_MAJOR_VERSION << 16 | (uint8_t)OBT_MINOR_VERSION << 8 | (uint8_t)OBT_PATCH_VERSION));
    luaConfigReaderFactory->AddFieldsToAddByDefault("OBT_MAJOR_VERSION", OBT::ConfigField((uint8_t)OBT_MAJOR_VERSION));
    luaConfigReaderFactory->AddFieldsToAddByDefault("OBT_MINOR_VERSION", OBT::ConfigField((uint8_t)OBT_MINOR_VERSION));
    luaConfigReaderFactory->AddFieldsToAddByDefault("OBT_PATCH_VERSION", OBT::ConfigField((uint8_t)OBT_PATCH_VERSION));

    luaConfigReaderFactory->AddFieldsToAddByDefault("UnitName", OBT::ConfigField(buildData.unitName));

    luaConfigReaderFactory->AddFieldsToAddByDefault("System", OBT::ConfigField(buildData.osTarget));
    luaConfigReaderFactory->AddFieldsToAddByDefault("Architecture", OBT::ConfigField(buildData.cpuArchitectureTarget));
    luaConfigReaderFactory->AddFieldsToAddByDefault("Environment", OBT::ConfigField(buildData.envTarget));
    luaConfigReaderFactory->AddFieldsToAddByDefault("Cpu", OBT::ConfigField(buildData.cpuArchitectureTarget));


    OBT::ProjectBuildConfigManager buildConfigManager(*luaConfigReaderFactory, buildData.configFile);

    std::optional<OBT::TargetConfig> targetConfig = buildConfigManager.GetUnitConfig(buildData.unitType).targetConfig;
    if (!targetConfig.has_value())
        throw std::runtime_error("Target config doesn't exist for : " + buildData.unitType);

    fs::path targetFile = targetConfig.value().GetRealTargetRulesFilePath(buildData.target);

    OBT::ManagerUnitInfo mainUnitInfo{
        .unitName = buildData.unitName,
        .unitType = buildData.unitType,
        .targetFilePath = buildData.rootPath / targetFile,
        .targetName = buildData.target,
        .unitRootPath = buildData.rootPath,
        .systemTarget = buildData.osTarget, // TODO: Define target triple dynamically + by the command
        .cpuArchitectureTarget = buildData.cpuArchitectureTarget,
        .environmentTarget = buildData.envTarget, 
        .cpuTarget = buildData.cpuTarget,
        .toolchain = buildData.toolchain
    };
    OBT::ProjectUnitsManager unitManager(buildData.configFile, buildConfigManager, *luaConfigReaderFactory, mainUnitInfo);

    for(const auto& depData : buildData.dependencies)
    {
        OBT::TargetConfig targetConfig = buildConfigManager.GetUnitConfig(depData.unitType).targetConfig.value();
        fs::path targetFile = targetConfig.GetRealTargetRulesFilePath(depData.target);

        OBT::ManagerUnitInfo depUnitInfo{
            .unitName = depData.unitName,
            .unitType = depData.unitType,
            .targetFilePath = targetFile,
            .targetName = depData.target,
            .unitRootPath = depData.rootPath,
            .systemTarget = buildData.osTarget,
            .cpuArchitectureTarget = buildData.cpuArchitectureTarget,
            .environmentTarget = buildData.envTarget, 
            .cpuTarget = buildData.cpuTarget,
            .toolchain = buildData.toolchain // Useful for the toolchain compatibility check
        };
        unitManager.AddDependencyUnit(depUnitInfo);
    }   

    if(!unitManager.Process())
        throw std::runtime_error("Unknown unit manager processing error : Processing failed");

    OBT::ProjectModuleManager moduleManager(mainUnitInfo.unitName, *luaConfigReaderFactory, 
            buildConfigManager, unitManager, 
            std::vector<fs::path>({buildData.configFile}), 
            buildData.bCompileUnitTests);
    
    for (const auto& depData : buildData.dependencies)
        moduleManager.AddUnitModules(depData.unitName);

    OBT::LuaToolchainSelector tcSelector(
        OBT::GetToolchainPath() / "CommandScript",
        OBT::GetToolchainPath() / "Selection",
        OBT::GetToolchainPath() / "default-selector.lua",
        OBT::GetToolchainPath() / "CommandScript/common.lua"
    );

    auto modCompiler = std::make_unique<OBT::ProjectLuaModuleCompiler>(tcSelector);
    auto linker = std::make_unique<OBT::ProjectLuaUnitLinker>(tcSelector);

    auto mainUnitRules = unitManager.GetMainUnitRules();

    std::unordered_set<std::string> unitToCompile;
    for (const auto& [depName, depInfo] : mainUnitRules.dependencyUnits)
    {
        if (!depInfo.bCompile)
            continue;
        unitToCompile.insert(depName);
    }


    OBT::ProjectModuleDependencyHelper moduleDependencyHelper(
        buildConfigManager, moduleManager, unitManager, buildData.bCompileUnitTests);

    AppUnitCompiler comp(buildConfigManager, *modCompiler, moduleManager, unitManager,*linker, moduleDependencyHelper);
    

    std::vector<fs::path> unitSharedLibToCopy;
    for (const auto& [depName, depRules] : unitManager.GetAllUnitRules())
    {
        if (depName == buildData.unitName)
            continue;

        auto config = buildConfigManager.GetUnitConfig(depRules.unitType);
        if (config.buildType != OBT::UnitBuildType::SHARED)
            continue;

        const fs::path& buildOutput = unitManager.GetUnitRules(depName).GetBuildDirectory();
        if (!fs::is_directory(buildOutput))
            continue;
        
        for(const auto& dir : fs::directory_iterator(buildOutput))
        {
            if (dir.is_regular_file() && dir.path().extension() == ".so" || dir.path().extension() == ".dll" || dir.path().extension() == ".dylib")
                unitSharedLibToCopy.push_back(dir.path());
        }
    }


    // Compilation

    const fs::path& buildOutput = unitManager.GetMainUnitRules().GetBuildDirectory();
    for (const auto& dir : unitSharedLibToCopy)
    {
        fs::path dest = buildOutput / dir.filename();
        if (!fs::exists(dest))
            fs::create_directories(dest.parent_path());

        fs::copy_file(dir, dest, fs::copy_options::overwrite_existing);
    }

    OBT::CompileCommandManager compileCommandManager(buildOutput / "compile_commands.json");
    modCompiler->SetCompileCommandManager(&compileCommandManager);

    if (buildData.bCompileUnitTests)
    {
        if (fs::exists(buildOutput / "compile_commands.json"))
            compileCommandManager.Load(buildOutput / "compile_commands.json");

        std::vector<OBT::UnitRules> unitRulesToCompile;
        unitRulesToCompile.reserve(unitToCompile.size() + 1);

        unitRulesToCompile.push_back(mainUnitRules);

        for (const auto& subUnitName : unitToCompile)
            unitRulesToCompile.push_back(unitManager.GetUnitRules(subUnitName));

        bool bContainTests = false;

        for (const auto& unitRules : unitRulesToCompile)
        {
            auto testBuildDir = unitRules.GetTestBuildDirectory();
            if (std::filesystem::is_directory(testBuildDir))
                std::filesystem::remove_all(testBuildDir);

            for (const auto& [mod, modInfo] : unitRules.modules)
            {
                if (modInfo.moduleType == OBT::ModuleType::EXECUTABLE_TEST)
                {
                    bContainTests = true;
                    comp.CompileUnitTest(buildData.unitName, mod);
                }
            }
        }

        compileCommandManager.Save();
        
        if (!bContainTests)
            throw std::runtime_error("No executable tests found for unit: " + buildData.unitName);
        
        return;
    }


    for (const auto& subUnitName : unitToCompile)
        comp.CompileUnit(subUnitName);

    comp.CompileUnit(buildData.unitName);

    compileCommandManager.Save();
}
