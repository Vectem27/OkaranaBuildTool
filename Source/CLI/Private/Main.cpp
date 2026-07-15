#include <cstdlib>
#include <stdexcept>

#include "ConfigTypes.hpp"
#include "CoreException.hpp"
#include "FileHelper.hpp"
#include "BuildCmd.hpp"

#include "App.hpp"


#define fs std::filesystem


void OnBuild(const BuildCmd&, BuildData&);

int main(int argc, char** argv)
{
    CLI::App app{"App description"};
    BuildCmd buildCmd(&app);

    BuildData buildData;

    try 
    {
        buildCmd.onBuild([&buildData](const BuildCmd& cmd) {
            OnBuild(cmd, buildData);
        });

        CLI11_PARSE(app, argc, argv);

        App buildApp;
        buildApp.Build(buildData);
    }
    catch (CLI::ParseError &e)
    { 
        return app.exit(e); 
    }
    catch (OBT::ConfigError& e) 
    {
        std::cerr << "Config Error" << e.what() << std::endl;
        return EXIT_FAILURE;
    }
    catch (OBT::CoreException& e) 
    {
        std::cerr << "Core Error" << e.what() << std::endl;
        return EXIT_FAILURE;
    }
    catch (std::exception& e)
    {
        std::cerr << "Error: " << e.what() << std::endl;
        return EXIT_FAILURE;
    }
    catch (...)
    {
        std::cerr << "Unknown error" << std::endl;
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}

void OnBuild(const BuildCmd& cmd, BuildData& buildData)
{
    fs::path configFile;

    configFile = cmd.getConfigFilePath();
    if (configFile.empty())
    {
        configFile = OBT::GetScriptsPath() / "DefaultBuildConfig.lua";
        if (!fs::exists(configFile) || !fs::is_regular_file(configFile))
            throw std::runtime_error("Default config file is missing from the tool.");
    }
    else if (!fs::exists(configFile) || !fs::is_regular_file(configFile))
        throw std::runtime_error("Invalid config file path : " + configFile.string());

    buildData.configFile = configFile;

    buildData.rootPath = cmd.getRootPath();
    buildData.unitFileFilePath = cmd.getUnitFilePath();
    buildData.target = cmd.getTarget();

    auto dependenciesDef = cmd.getDependencies();

    for (const auto& [rootPath, unitFilePath, targetName] : dependenciesDef)
        buildData.dependencies.push_back({rootPath, unitFilePath, targetName});
}
