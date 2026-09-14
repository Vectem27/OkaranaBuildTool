#include "ProjectUnitsManager.hpp"

#include "BuildException.hpp"
#include "ConfigTable.hpp"
#include "IBuildConfigManager.hpp"
#include "IConfigReader.hpp"
#include "IConfigReaderFactory.hpp"
#include "IUnitManager.hpp"
#include <filesystem>

namespace fs = std::filesystem;

static fs::path FindSubUnitDirectory(const fs::path& root, std::filesystem::path unitRulesFilePath)
{
    for (const auto& entry : fs::recursive_directory_iterator(root))
    {
        if (!entry.is_directory())
            continue;

        const fs::path directoryPath = entry.path();

        if (fs::is_directory(directoryPath) && fs::is_regular_file(directoryPath / unitRulesFilePath))
            return directoryPath;
    }

    return {};
}

using namespace OBT;

ProjectUnitsManager::ProjectUnitsManager(
    const std::filesystem::path& configFilePath,
    const IBuildConfigManager& buildConfigManager, 
    const IConfigReaderFactory& configReaderFactory, 
    const ManagerUnitInfo& mainUnitConfig)
    : configFilePath(configFilePath), buildConfigManager(buildConfigManager), configReaderFactory(configReaderFactory)
{
    UnitRules rules = ProcessUnit(mainUnitConfig);
    cachedMainUnitRules = rules;
    unitsRules[mainUnitConfig.unitName] = rules;
}

void ProjectUnitsManager::AddDependencyUnit(const ManagerUnitInfo& unitConfig)
{
    UnitRules rules = ProcessUnit(unitConfig);
    unitsRules[unitConfig.unitName] = rules;
}

UnitRules ProjectUnitsManager::GetMainUnitRules()
{
    return cachedMainUnitRules;
}

UnitRules ProjectUnitsManager::GetUnitRules(const std::string& unitName)
{
    try 
    {
        return unitsRules.at(unitName);
    }
    catch (...)
    {
        throw BuildException("Trying to access undefined unit rules : " + unitName);
    }
}

UnitRules ProjectUnitsManager::ProcessUnit(const ManagerUnitInfo& unitInfo)
{
    const std::string UNIT_RULES_MODULES_FIELD = "Modules";

    UnitRules result;
    result.name = unitInfo.unitName;
    result.unitType = unitInfo.unitType;
    result.unitRootPath = unitInfo.unitRootPath;

    UnitConfig config = buildConfigManager.GetUnitConfig(unitInfo.unitType);

    IConfigReader* configReader = configReaderFactory.CreateConfigReader();
    configReader->Read(configFilePath);
    configReader->Read(unitInfo.targetFilePath);
    configReader->Read(unitInfo.unitRootPath / config.GetRealUnitRulesFileName(unitInfo.unitName));

    ConfigTable unitRulesField = configReader->GetField(config.GetRealUnitRulesFieldName(unitInfo.unitName)).GetAsTable();

    // Read modules
    ConfigTable modulesField = unitRulesField.GetField(UNIT_RULES_MODULES_FIELD).GetAsTable();
    modulesField.Each([&, this](const std::string& moduleName, ConfigField& field) {
        ConfigTable moduleInfo = field.GetAsTable();

        result.modules[moduleName] = UnitModuleData{
            .moduleName = moduleName
        };  
    });

    // Read Sub-units

    for(const auto& subUnitConfig : config.subUnitsConfig)
    {
        if (!unitRulesField.HasField(subUnitConfig.fieldName))
            continue;

        ConfigTable subUnitField = unitRulesField.GetField(subUnitConfig.fieldName);
        subUnitField.Each([&, this](const std::string& subUnitName, ConfigField& field) {
            ConfigTable subUnitInfo = field.GetAsTable();

            result.subUnits[subUnitName] = SubUnitsData{
                .unitName = subUnitName,
                .unitType = subUnitConfig.unitType
            };
        });
    }

    // Process sub units info

    for(const auto& [name, data] : result.subUnits)
    {
        SubUnitConfig subUnitConfig;
        for(const auto& conf : config.subUnitsConfig)
        {
            if (conf.unitType == data.unitType)
            {
                subUnitConfig = conf;
                break;
            }
        }

        std::filesystem::path subUnitRulesFile = buildConfigManager.GetUnitConfig(data.unitType).GetRealUnitRulesFileName(name);

        std::filesystem::path subUnitDir = FindSubUnitDirectory(
                unitInfo.unitRootPath / subUnitConfig.subUnitDirectory, 
                subUnitRulesFile);

        ManagerUnitInfo subUnitInfo = ManagerUnitInfo{
            .unitName = name,
            .unitType = data.unitType,
            .targetFilePath = unitInfo.targetFilePath,
            .unitRootPath = subUnitDir,
            .unitRulesFilePath = subUnitDir / subUnitRulesFile
        };

        unitsRules[name] = ProcessUnit(subUnitInfo);
    }

    return result;
}
