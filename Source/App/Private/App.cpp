#include "App.hpp"

#include <iostream>
#include <ostream>

void App::Build(const BuildData& buildData)
{
    std::cout << "Build Start\n";

    std::cout << "Config file path: " << buildData.configFile << '\n';
    std::cout << "Projet root: " << buildData.rootPath << '\n';
    std::cout << "Unit file: " << buildData.unitFileFilePath << '\n';
    std::cout << "Target: " << buildData.target << '\n';

    std::cout << "Dependancies : \n";
    for (const auto& [root, unit, target] : buildData.dependencies)
        std::cout << "Dependancy{Root: " << root << ", UnitFile: " << unit << ", Target: " << target << "}\n";

    std::cout << std::flush;
}
