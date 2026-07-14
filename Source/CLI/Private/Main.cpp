#include <stdexcept>

#include "FileHelper.hpp"
#include "BuildCmd.hpp"


#define fs std::filesystem
struct Dependency
{
    fs::path rootPath;
    fs::path unitFilePath;
    std::string target;
};


int main(int argc, char** argv)
{
    CLI::App app{"App description"};
    BuildCmd buildCmd(&app);

    fs::path configFile;
    fs::path unit;
    std::vector<Dependency> dependencies;

    try 
    {
        buildCmd.onBuild([&configFile](const BuildCmd& cmd) {
            configFile = cmd.getConfigFilePath();
            if (configFile.empty())
            {
                configFile = OBT::GetScriptsPath() / "DefaultBuildConfig.lua";
                if (!fs::exists(configFile) || !fs::is_regular_file(configFile))
                    throw std::runtime_error("Default config file is missing from the tool.");
            }
            else if (!fs::exists(configFile) || !fs::is_regular_file(configFile))
                throw std::runtime_error("Invalid config file path : " + configFile.string());

        });

        CLI11_PARSE(app, argc, argv);
    }
    catch (const CLI::ParseError &e)
    { 
        return app.exit(e); 
    }
    catch (const std::exception& e)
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