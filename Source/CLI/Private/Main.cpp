#include "BuildCmd.hpp"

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
    });

    CLI11_PARSE(app, argc, argv);

    return EXIT_SUCCESS;
}