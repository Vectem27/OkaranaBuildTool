#include "App.hpp"

#include <iostream>
#include <ostream>
#include <stdexcept>

#include "IBuildConfigManager.hpp"
#include "LuaConfigReaderFactory.hpp"
#include "ProjectBuildConfigManager.hpp"
#include "ProjectUnitsManager.hpp"
#include "ProjectModuleManager.hpp"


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

    std::filesystem::path targetFile = targetConfig.value().GetRealTargetRulesFilePath(buildData.target);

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
        std::filesystem::path targetFile = targetConfig.GetRealTargetRulesFilePath(depData.target);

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

    OBT::ProjectModuleManager moduleManager(mainUnitInfo.unitName, luaConfigReaderFactory, buildconfigManager, unitManager, std::vector<std::filesystem::path>({buildData.configFile}));
    // Do the same for the main unit sub units
}
