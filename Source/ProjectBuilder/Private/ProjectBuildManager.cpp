#include "ProjectBuildManager.hpp"

#include "ConfigCommonChecker.hpp"
#include "ConfigTable.hpp"
#include "ConfigField.hpp"
#include "CoreException.hpp"
#include "IBuildConfigManager.hpp"
#include "IConfigReaderFactory.hpp"
#include <memory>

#include "IConfigReader.hpp"

#include <iostream> // TODO: Remove this include when the test is done

using namespace OBT;

ProjectBuildManager::ProjectBuildManager(IConfigReaderFactory& configReaderFactory, const std::filesystem::path& configFilePath)
{
    auto configReader = std::unique_ptr<IConfigReader>(configReaderFactory.CreateConfigReader());
    configReader->Read(configFilePath);


    std::cout << "Fetching units types from config file: " << configFilePath << std::endl;

    configReader->GetField("units").Check(Checker::IsTable).CheckTable([this](ConfigTable& units){
        try 
        {
            units.Each([this](const std::string& unitType, const ConfigField& field){
                if (field.GetType() != ConfigFieldType::TABLE)
                {
                    std::cout << "Unit type: " << unitType << " (skipped, field is not a table)" << std::endl;
                    return;
                }

                std::cout << "Unit type: " << unitType << std::endl;

                UnitConfig unitTypeConfig = ParseUnitTypeConfig(field);
            });
        } 
        catch (const OBT::CoreException& e)
        {
            return e.what();
        }
        return "";
    });
}


UnitConfig ProjectBuildManager::GetUnitConfig(const std::string& unitType) const
{
    return UnitConfig();
}
