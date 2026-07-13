#include "BuildCmd.hpp"

#include "LuaConfigReader.hpp"
#include "ConfigCommonChecker.hpp"

int main(int argc, char** argv)
{
    CLI::App app{"App description"};
    BuildCmd buildCmd(&app);

    buildCmd.onBuild([](const BuildCmd& cmd) {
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

        configReader.GetField("OUTPUT").Check(OBT::Checker::IsTable).Each([](const std::string& key, const OBT::ConfigField& value) {
            std::cout << "Key: " << key << ", Value: " << value << std::endl;
        });

        configReader.GetField("OUTPUT").Check(OBT::Checker::IsBool);
    });

    CLI11_PARSE(app, argc, argv);

    return EXIT_SUCCESS;
}