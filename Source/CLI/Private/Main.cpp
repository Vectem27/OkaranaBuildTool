#include "BuildCmd.hpp"

#include "LuaConfigReader.hpp"
#include <iterator>

int main(int argc, char** argv)
{
    CLI::App app{"App description"};
    BuildCmd buildCmd(&app);

    buildCmd.onBuild([](const BuildCmd& cmd) {
        std::cout << "Root path: " << cmd.getRootPath() << std::endl;
        std::cout << "Unit file path: " << cmd.getUnitFilePath() << std::endl;
        std::cout << "Target: " << cmd.getTarget() << std::endl;

        auto dependancies = cmd.getDependancies();
        for (const auto& dependancy : dependancies)
        {
            std::cout << "Dependancy - Root path: " << dependancy.rootPath
                      << ", Unit file: " << dependancy.relativeUnitFile
                      << ", Target: " << dependancy.target << std::endl;
        }

        if (!cmd.getConfigFilePath().empty())
            std::cout << "Config file path: " << cmd.getConfigFilePath() << std::endl;

        std::cout << "=====================================================" << std::endl;

        OBT::LuaConfigReader configReader;
        configReader.Read(cmd.getUnitFilePath());

        std::cout << "Config read" << std::endl;

        std::cout << configReader.GetField("testField") << std::endl;

        auto field = configReader.GetField("testField").Check([](const std::string& value) {
            return value == "Hello World";
        }).Transform([](const std::string& value) {
            return value + " - Transformed";
        });

        std::cout << "Checked and transformed: " << field << std::endl;
        std::cout << "Checked and transformed ref: " << configReader.GetField("testField") << std::endl;

    });

    CLI11_PARSE(app, argc, argv);

    return EXIT_SUCCESS;
}