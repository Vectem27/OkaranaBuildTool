#include "BuildCmd.hpp"

#include "LuaConfigReader.hpp"
#include "ConfigCommonChecker.hpp"

int main(int argc, char** argv)
{
    CLI::App app{"App description"};
    BuildCmd buildCmd(&app);

    try 
    {
        buildCmd.onBuild([](const BuildCmd& cmd) {
            std::cout << "=====================================================" << std::endl;

            OBT::LuaConfigReader configReader;
            configReader.Read(cmd.getUnitFilePath());

            std::cout << "Config read" << std::endl;

            std::cout << configReader.GetField("testField") << std::endl;

            auto field = configReader.GetField("testField").CheckString([](std::string value) {
                return value == "Hello World" ? "" : "Value is not 'Hello World'";
            }).TransformString([](const std::string& value) {
                return value + " - Transformed";
            });

            std::cout << "Checked and transformed: " << field << std::endl;
            std::cout << "Checked and transformed ref: " << configReader.GetField("testField") << std::endl;

            configReader.GetField("OUTPUT").Check(OBT::Checker::IsTable).Each([](const std::string& key, const OBT::ConfigField& value) {
                std::cout << "Key: " << key << ", Value: " << value << std::endl;
            });

            configReader.GetField("OUTPUT").Check(OBT::Checker::IsBool);
        });

        CLI11_PARSE(app, argc, argv);
    }
    catch (const CLI::ParseError &e) 
    {
        return app.exit(e);
    }
    catch (const OBT::ConfigException& e)
    {
        std::cerr << "Config error: " << e.what() << std::endl;
        return EXIT_FAILURE;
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