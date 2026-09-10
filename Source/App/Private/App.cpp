#include "App.hpp"

#include <iostream>
#include <ostream>

#include "LuaConfigReaderFactory.hpp"
#include "ProjectBuildConfigManager.hpp"


void App::Build(const AppBuildData& buildData)
{
    std::cout << "=====================================================\n\n" << std::flush;

    std::cout << "Build Start\n";

    std::cout << "Config file path: " << buildData.configFile << '\n';
    std::cout << "Projet root: " << buildData.rootPath << '\n';
    std::cout << "Unit name: " << buildData.unitName << '\n';
    std::cout << "Target: " << buildData.target << '\n';

    std::cout << "Dependancies : \n";
    for (const auto& [root, unit, target] : buildData.dependencies)
        std::cout << "Dependancy{Root: " << root << ", UnitName: " << unit << ", Target: " << target << "}\n";

    std::cout << "\n=====================================================\n\n" << std::flush;

    OBT::LuaConfigReaderFactory luaConfigReaderFactory = OBT::LuaConfigReaderFactory();

    OBT::ProjectBuildConfigManager buildManager(luaConfigReaderFactory, buildData.configFile);
}
