#include "ProjectUnitsManager.hpp"

#include "BuildException.hpp"
#include "ConfigTable.hpp"
#include "IBuildConfigManager.hpp"
#include "IConfigReader.hpp"
#include "IConfigReaderFactory.hpp"
#include "IUnitManager.hpp"
#include <filesystem>
#include <string>
#include <unordered_map>

namespace fs = std::filesystem;

static fs::path FindSubUnitDirectory(const fs::path& root, std::filesystem::path unitRulesFilePath)
{
    if (!fs::is_directory(root))
        return {};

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
    isInititalized = false;
    unprocessedUnits = {};
    unitsRules = {};
    UnitRules rules = ProcessUnit(mainUnitConfig);
    cachedMainUnitRules = rules;
    unitsRules[mainUnitConfig.unitName] = rules;
}

void ProjectUnitsManager::AddDependencyUnit(const ManagerUnitInfo& unitConfig)
{
    UnitRules rules = ProcessUnit(unitConfig);
    unitsRules[unitConfig.unitName] = rules;
    
    cachedMainUnitRules.dependencyUnits[unitConfig.unitName] = SubUnitsData{
        .unitName = unitConfig.unitName,
        .unitType = unitConfig.unitType,
        .bCompile = false
    };

    unitsRules[cachedMainUnitRules.name] = cachedMainUnitRules;
}

UnitRules ProjectUnitsManager::GetMainUnitRules() const
{
    return cachedMainUnitRules;
}

UnitRules ProjectUnitsManager::GetUnitRules(const std::string& unitName) const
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
    // TODO: Add the linked target to the rules

    if (isInititalized)
        throw BuildException("Trying to process unit after unit manager initialization");

    const std::string UNIT_RULES_MODULES_FIELD = "Modules";
    const std::string SUB_UNIT_COMPILE_FIELD = "Compile";

    UnitRules result;
    result.name = unitInfo.unitName;
    result.unitType = unitInfo.unitType;
    result.unitRootPath = unitInfo.unitRootPath;

    UnitConfig config = buildConfigManager.GetUnitConfig(unitInfo.unitType);
    result.unitRulesFilePath = unitInfo.unitRootPath / config.GetRealUnitRulesFileName(unitInfo.unitName);

    auto configReader = std::unique_ptr<IConfigReader>(configReaderFactory.CreateConfigReader());
    configReader->Read(configFilePath);
    configReader->Read(unitInfo.targetFilePath);

    configReader->GetField(config.targetConfig->GetRealTargetRulesFieldName(unitInfo.targetName))
        .GetAsTable().Each([&result, &unitName = unitInfo.unitName](const std::string& name, ConfigField& field) {
            if (field.GetType() == ConfigFieldType::STRING)
                result.target.targetProperties[name] = field.GetAsString();
            else if (field.GetType() == ConfigFieldType::FLOAT)
                result.target.targetProperties[name] = std::to_string(field.GetAsFloat());
            else if (field.GetType() == ConfigFieldType::INT)
                result.target.targetProperties[name] = std::to_string(field.GetAsInt());
            else if (field.GetType() == ConfigFieldType::BOOL)
                result.target.targetProperties[name] = field.GetAsBool() ? "true" : "false";
            else
                throw BuildException("Invalid target property type for unit : " + unitName);
        });

    result.target.targetName = unitInfo.targetName;
    result.target.system = unitInfo.systemTarget;
    result.target.cpuArchitecture = unitInfo.cpuArchitectureTarget;
    result.target.environment = unitInfo.environmentTarget;

    configReader->Read(result.unitRulesFilePath);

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
            if (unprocessedUnits.contains(subUnitName) || unitsRules.contains(subUnitName))
                throw BuildException("Multiple units with the same name : " + subUnitName);

            ConfigTable subUnitInfo = field.GetAsTable();

            bool bCompile = false;
            if (subUnitInfo.HasField(SUB_UNIT_COMPILE_FIELD))
                bCompile = subUnitInfo.GetField(SUB_UNIT_COMPILE_FIELD).GetAsBool();

            SubUnitsData subData{
                .unitName = subUnitName,
                .unitType = subUnitConfig.unitType,
                .bCompile = bCompile
            };

            result.dependencyUnits[subUnitName] = subData;

            unprocessedUnits[subUnitName] = subData;
        });
    }

    // Process sub units info

    std::unordered_map<std::string, ManagerUnitInfo> managerUnitInfoToProcess;

    // Try to process remaining sub units
    for(auto it = unprocessedUnits.begin(); it != unprocessedUnits.end();)
    {
        const std::string& name = it->first;
        const auto& data = it->second;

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

        if (subUnitDir.empty()) // Continue if doesn't exists
        {
            it = unprocessedUnits.erase(it);
            continue;
        }

        ManagerUnitInfo subUnitInfo = ManagerUnitInfo{
            .unitName = name,
            .unitType = data.unitType,
            .targetFilePath = unitInfo.targetFilePath,
            .unitRootPath = subUnitDir,
            .unitRulesFilePath = subUnitDir / subUnitRulesFile
        };
        managerUnitInfoToProcess[name] = subUnitInfo;
        ++it;
    }

    for(const auto& [name, data] : managerUnitInfoToProcess)
        unitsRules[name] = ProcessUnit(data);


    return result;
}

bool ProjectUnitsManager::Process()
{
    isInititalized = true;
    return unprocessedUnits.empty();
}


std::unordered_map<std::string, std::string> ProjectUnitsManager::ReadTargetProperties(const std::filesystem::path& targetFile, const std::string& targetFieldName) const
{
    std::unordered_map<std::string, std::string> properties;
    

    

    return properties;
}