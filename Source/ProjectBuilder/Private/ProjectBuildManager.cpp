#include "ProjectBuildManager.hpp"

#include "ConfigCommonChecker.hpp"
#include "ConfigTable.hpp"
#include "CoreException.hpp"
#include "IConfigReaderFactory.hpp"
#include <memory>

#include "IConfigReader.hpp"

using namespace OBT;

ProjectBuildManager::ProjectBuildManager(IConfigReaderFactory& configReaderFactory, const std::filesystem::path& configFilePath)
{
    auto configReader = std::unique_ptr<IConfigReader>(configReaderFactory.CreateConfigReader());
    configReader->Read(configFilePath);


    configReader->GetField("units").Check(Checker::IsTable).CheckTable([](ConfigTable& units){
        try 
        {
            units.GetField("Test").Check(Checker::IsFloat);
        } 
        catch (const OBT::CoreException& e)
        {
            return "Missing field in table : units";
        }
        return "";
    });
}


UnitConfig ProjectBuildManager::GetUnitConfig(const std::string& unitType) const
{
    return UnitConfig();
}
