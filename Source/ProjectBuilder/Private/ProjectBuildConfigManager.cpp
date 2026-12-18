#include "ProjectBuildConfigManager.hpp"

#include "ConfigTable.hpp"
#include "ConfigField.hpp"
#include "CoreException.hpp"
#include "IBuildConfigManager.hpp"
#include "IConfigReaderFactory.hpp"
#include <memory>

#include "IConfigReader.hpp"

#include <iostream> // TODO: Remove this include when the test is done

using namespace OBT;

ProjectBuildConfigManager::ProjectBuildConfigManager(IConfigReaderFactory& configReaderFactory, const std::filesystem::path& configFilePath)
{
    this->configFilePath = configFilePath;
    auto configReader = std::unique_ptr<IConfigReader>(configReaderFactory.CreateConfigReader());
    configReader->Read(configFilePath);


    //std::cout << "Fetching units types from config file: " << configFilePath << std::endl;

    configReader->GetField("Units").CheckTable([this](const ConfigTable& units){
        try 
        {
            units.Each([this](const std::string& unitType, const ConfigField& field) {
                if (field.GetType() != ConfigFieldType::TABLE)
                {
                    std::cout << "Unit type: " << unitType << " (skipped, field is not a table)" << std::endl;
                    return;
                }

                //std::cout << "Unit type: " << unitType << std::endl;

                UnitConfig unitTypeConfig = ParseUnitTypeConfig(unitType, field.GetAsTable());
                unitConfigs.push_back(unitTypeConfig);
            });
        } 
        catch (const OBT::CoreException& e)
        {
            return e.what();
        }
        return "";
    });
}


UnitConfig ProjectBuildConfigManager::ParseUnitTypeConfig(const std::string& unitTypeName, const ConfigTable& unitTypeField)
{
    const std::string UNIT_RULES_FILE_NAME_FIELD = "UnitRulesFileName";
    const std::string UNIT_RULES_FIELD_NAME_FIELD = "UnitRulesFieldName";

    const std::string BUILD_DIRECTORY_FIELD = "BuildDirectory";

    const std::string MODULE_DIRECTORY_FIELD = "ModuleDirectories";
    const std::string MODULE_RULES_FILE_NAME_FIELD = "ModuleRulesFileName";
    const std::string MODULE_RULES_FIELD_NAME_FIELD = "ModuleRulesFieldName";

    const std::string UNIT_TEST_MODULE_DIRECTORY_FIELD = "UnitTestModuleDirectories";


    const std::string TARGETS_DIRECTORY_FIELD = "TargetsDirectory";
    const std::string TARGET_RULES_FILE_NAME_FIELD = "TargetRulesFileName";
    const std::string TARGET_RULES_FIELD_NAME_FIELD = "TargetRulesFieldName";

    const std::string SUBUNITS_FIELD = "SubUnits";

    const std::string BUILD_TYPE_FIELD = "BuildType";

    //std::cout << "Parsing unit type config for: " << unitTypeName << std::endl;

    UnitConfig config;

    config.unitType = unitTypeName;

    config.unitRulesFileName = unitTypeField.GetField(UNIT_RULES_FILE_NAME_FIELD).GetAsString();
    config.unitRulesFieldName = unitTypeField.GetField(UNIT_RULES_FIELD_NAME_FIELD).GetAsString();

    config.buildDir = unitTypeField.GetField(BUILD_DIRECTORY_FIELD).GetAsString();
    unitTypeField.GetField(MODULE_DIRECTORY_FIELD).GetAsTable().Each([&, this](const std::string fieldName, const ConfigField& field){
        config.modulesConfig.moduleDirs.push_back(field.GetAsString());
    });
    config.modulesConfig.moduleRulesFileName = unitTypeField.GetField(MODULE_RULES_FILE_NAME_FIELD).GetAsString();
    config.modulesConfig.moduleRulesFieldName = unitTypeField.GetField(MODULE_RULES_FIELD_NAME_FIELD).GetAsString();

    if (unitTypeField.HasField(UNIT_TEST_MODULE_DIRECTORY_FIELD))
    {
        unitTypeField.GetField(UNIT_TEST_MODULE_DIRECTORY_FIELD).GetAsTable().Each([&, this](const std::string fieldName, const ConfigField& field){
            if (!config.modulesConfig.unitTestModuleDirs.has_value())
                config.modulesConfig.unitTestModuleDirs.emplace();
            config.modulesConfig.unitTestModuleDirs.value().push_back(field.GetAsString());
        });
    }

    if (unitTypeField.HasField(BUILD_TYPE_FIELD))
    {
        auto buildTypeStr = unitTypeField.GetField(BUILD_TYPE_FIELD).GetAsString();

        if (buildTypeStr == "Executable")
            config.buildType = UnitBuildType::EXECUTABLE;
        else if (buildTypeStr == "Static")
            config.buildType = UnitBuildType::STATIC;
        else if (buildTypeStr == "Shared")
            config.buildType = UnitBuildType::SHARED;
        else
        {
            std::cout << "Warning: Unknown unit build type '" << buildTypeStr << ", the field is set by default to 'Executable'" << std::endl;
            config.buildType = UnitBuildType::EXECUTABLE;
        }
    }


    if (unitTypeField.HasField(SUBUNITS_FIELD))
    {
        unitTypeField.GetField(SUBUNITS_FIELD).GetAsTable().Each([&, this](const std::string fieldName, const ConfigField& field){
            SubUnitConfig subUnitConfig = ParseSubUnitConfig(fieldName, field.GetAsTable());
            config.subUnitsConfig.push_back(subUnitConfig);
        });
    }

    if (!unitTypeField.HasField(TARGETS_DIRECTORY_FIELD))
        return config;

    config.targetConfig.emplace();
    config.targetConfig->targetsDir = unitTypeField.GetField(TARGETS_DIRECTORY_FIELD).GetAsString();
    config.targetConfig->targetRulesFileName = unitTypeField.GetField(TARGET_RULES_FILE_NAME_FIELD).GetAsString();
    config.targetConfig->targetRulesFieldName = unitTypeField.GetField(TARGET_RULES_FIELD_NAME_FIELD).GetAsString();

    return config;
}

SubUnitConfig ProjectBuildConfigManager::ParseSubUnitConfig(const std::string& subUnitRuleName, const ConfigTable& subUnitsTable)
{
    //std::cout << "Parsing sub-unit config : " << subUnitRuleName << std::endl;

    const std::string SUBUNIT_DIRECTORY_FIELD = "SubUnitDirectory";
    const std::string SUBUNIT_TYPE_FIELD = "UnitType";
    const std::string SUBUNIT_FIELD_NAME_FIELD = "FieldName";

    SubUnitConfig config;
    config.unitType = subUnitsTable.GetField(SUBUNIT_TYPE_FIELD).GetAsString();
    config.subUnitDirectory = subUnitsTable.GetField(SUBUNIT_DIRECTORY_FIELD).GetAsString();
    config.fieldName = subUnitsTable.GetField(SUBUNIT_FIELD_NAME_FIELD).GetAsString();

    return config;
}


UnitConfig ProjectBuildConfigManager::GetUnitConfig(const std::string& unitType) const
{
    for(const auto& conf : unitConfigs)
    {
        if(conf.unitType == unitType)
            return conf;
    }

    throw CoreException("Unit type config for '" + unitType + "' not found");
}
