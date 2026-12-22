#include <cstdlib>
#include <stdexcept>

#include "ConfigTypes.hpp"
#include "CoreException.hpp"
#include "FileHelper.hpp"
#include "BuildCmd.hpp"

#include "App.hpp"


#define fs std::filesystem


void OnBuildCheck(const BuildCmd&, AppBuildData&);

int main(int argc, char** argv)
{
    CLI::App app{"App description"};

    app.set_version_flag("-v,--version", std::string("OBT version: ") + std::to_string(OBT_MAJOR_VERSION) + "." + std::to_string(OBT_MINOR_VERSION) + "." + std::to_string(OBT_PATCH_VERSION));

    BuildCmd buildCmd(&app);

    AppBuildData buildData;

    try 
    {
        buildCmd.onBuild([&buildData](const BuildCmd& cmd) {
            OnBuildCheck(cmd, buildData);

            App buildApp;
            if (!cmd.GetCompileOnlyTests())
                buildApp.Build(buildData);
            if (cmd.GetCompileUnitTests())
            {
                buildData.bCompileUnitTests = true;
                buildApp.Build(buildData);
            }
        });

        CLI11_PARSE(app, argc, argv);
    }
    catch (CLI::ParseError &e)
    { 
        return app.exit(e); 
    }
    catch (OBT::ConfigError& e) 
    {
        std::cerr << "Config Error: " << e.what() << std::endl;
        return EXIT_FAILURE;
    }
    catch (OBT::CoreException& e) 
    {
        std::cerr << "Core Error: " << e.what() << std::endl;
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

void OnBuildCheck(const BuildCmd& cmd, AppBuildData& buildData)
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
    buildData.unitName = cmd.getUnitName();
    buildData.target = cmd.getTarget();
    buildData.unitType = cmd.getUnitType();

    buildData.osTarget = cmd.GetTargetSystem();
    buildData.cpuArchitectureTarget = cmd.GetTargetCpuArchitecture();
    buildData.cpuTarget = cmd.GetTargetCpu();
    buildData.envTarget = cmd.GetTargetEnvironment();
    buildData.toolchain = cmd.GetToolchain();

    auto dependenciesDef = cmd.getDependencies();

    for (const auto& [rootPath, unitName, unitType, targetName] : dependenciesDef)
        buildData.dependencies.push_back({rootPath, unitName, unitType, targetName});
}
