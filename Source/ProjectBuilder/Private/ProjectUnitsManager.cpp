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

#include "MetaFileHelper.hpp"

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
    UnitRules rules = ProcessUnit(mainUnitConfig, /*bIsMainUnit=*/ true);
    cachedMainUnitRules = rules;
}

void ProjectUnitsManager::AddDependencyUnit(const ManagerUnitInfo& unitConfig)
{
    UnitRules rules = ProcessUnit(unitConfig);
    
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

UnitRules ProjectUnitsManager::ProcessUnit(const ManagerUnitInfo& unitInfo, bool bIsMainUnit)
{
    // TODO: Add the linked target to the rules

    if (isInititalized)
        throw BuildException("Trying to process unit after unit manager initialization");

    const std::string UNIT_RULES_MODULES_FIELD = "Modules";
    const std::string SUB_UNIT_COMPILE_FIELD = "Compile";

    const std::string TARGET_DEFINITIONS_FIELD = "Definitions";
    const std::string TARGET_UNDEFINITIONS_FIELD = "Undefinitions";

    const std::string UNIT_DEFINITIONS_FIELD = "Definitions";
    const std::string UNIT_UNDEFINITIONS_FIELD = "Undefinitions";

    const std::string UNIT_UNITTEST_MODULES_FIELD = "UnitTestModules";
    const std::string UNIT_UNITTEST_MODULES_CONTAIN_TESTS_FIELD = "ContainTests";

    UnitRules result;
    result.name = unitInfo.unitName;
    result.unitType = unitInfo.unitType;
    result.unitRootPath = unitInfo.unitRootPath;

    UnitConfig config = buildConfigManager.GetUnitConfig(unitInfo.unitType);
    result.unitRulesFilePath = unitInfo.unitRootPath / config.GetRealUnitRulesFileName(unitInfo.unitName);

    auto configReader = std::unique_ptr<IConfigReader>(configReaderFactory.CreateConfigReader());
    configReader->Read(configFilePath);
    configReader->Read(unitInfo.targetFilePath);


    if (unitInfo.parentUnitName.empty() && !config.targetConfig.has_value())
        throw BuildException("Unit '" + unitInfo.unitName + "' is a main unit and doesn't have a target config");

    auto targetConfig = unitInfo.parentUnitName.empty() ? config.targetConfig.value() : GetUnitConfigTarget(unitInfo.parentUnitName);

    ConfigTable targetRulesField = configReader->GetField(targetConfig.GetRealTargetRulesFieldName(unitInfo.targetName)).GetAsTable();
    targetRulesField.Each([&result, &unitName = unitInfo.unitName](const std::string& name, ConfigField& field) {
            if (field.GetType() == ConfigFieldType::TABLE)
                return;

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

    if (targetRulesField.HasField(TARGET_DEFINITIONS_FIELD))
    {
        targetRulesField.GetField(TARGET_DEFINITIONS_FIELD).GetAsTable().Each(
            [&result, &unitInfo](const std::string& name, ConfigField& def) {
                if (def.GetType() == ConfigFieldType::STRING)
                    result.definitions[name] = def.GetAsString();
                else if (def.GetType() == ConfigFieldType::FLOAT)
                    result.definitions[name] = std::to_string(def.GetAsFloat());
                else if (def.GetType() == ConfigFieldType::INT)
                    result.definitions[name] = std::to_string(def.GetAsInt());
                else if (def.GetType() == ConfigFieldType::BOOL)
                    result.definitions[name] = def.GetAsBool() ? "true" : "false";
                else
                    throw BuildException("Invalid definition type for unit : " + unitInfo.unitName);
            });
    }

    if (targetRulesField.HasField(TARGET_UNDEFINITIONS_FIELD))
    {
        targetRulesField.GetField(TARGET_UNDEFINITIONS_FIELD)
            .GetAsTable().Each([&result](const std::string& name, ConfigField& undef) {
                result.undefinitions.push_back(undef.GetAsString());
            });
    }
    

    result.target.targetName = unitInfo.targetName;
    result.target.system = unitInfo.systemTarget;
    result.target.cpuArchitecture = unitInfo.cpuArchitectureTarget;
    result.target.environment = unitInfo.environmentTarget;
    result.target.cpu = unitInfo.cpuTarget;
    result.target.toolchain = unitInfo.toolchain;

    configReader->AddField("ScriptType", ConfigField("UnitRead"));
    
    configReader->AddField("IsMainUnit", ConfigField(bIsMainUnit));
    configReader->AddField("MainUnitType", ConfigField(bIsMainUnit ? result.unitType : GetMainUnitRules().unitType));
    configReader->AddField("MainUnitRoot", ConfigField((bIsMainUnit ? result.unitRootPath : GetMainUnitRules().unitRootPath).string()));
    configReader->AddField("MainUnitBuildOutputDirectory", ConfigField((bIsMainUnit ? result.GetBuildDirectory() : GetMainUnitRules().GetBuildDirectory()).string()));
    
    configReader->AddField("UnitType", ConfigField(result.unitType));
    configReader->AddField("UnitRoot", ConfigField(result.unitRootPath.string()));
    configReader->AddField("BuildOutputDirectory", ConfigField(result.GetBuildDirectory().string()));

    configReader->Read(result.unitRulesFilePath);

    ConfigTable unitRulesField = configReader->GetField(config.GetRealUnitRulesFieldName(unitInfo.unitName)).GetAsTable();

    // Read modules
    ConfigTable modulesField = unitRulesField.GetField(UNIT_RULES_MODULES_FIELD).GetAsTable();
    modulesField.Each([&, this](const std::string& moduleName, ConfigField& field) {
        ConfigTable moduleInfo = field.GetAsTable();

        result.modules[moduleName] = UnitModuleData{
            .moduleName = moduleName,
            .moduleType = ModuleType::REGULAR,
        };  
    });

    if (unitRulesField.HasField(UNIT_UNITTEST_MODULES_FIELD))
    {
        ConfigTable unitTestsModulesField = unitRulesField.GetField(UNIT_UNITTEST_MODULES_FIELD).GetAsTable();
        unitTestsModulesField.Each([&, this](const std::string& moduleName, ConfigField& field) {
            ConfigTable moduleInfo = field.GetAsTable();
            bool bContainTests = false;
            if (moduleInfo.HasField(UNIT_UNITTEST_MODULES_CONTAIN_TESTS_FIELD))
                bContainTests = moduleInfo.GetField(UNIT_UNITTEST_MODULES_CONTAIN_TESTS_FIELD).GetAsBool();

            result.modules[moduleName] = UnitModuleData{
                .moduleName = moduleName,
                .moduleType = bContainTests ? ModuleType::EXECUTABLE_TEST : ModuleType::TEST
            };  
        });
    }

    // Read Sub-units

    for(const auto& subUnitConfig : config.subUnitsConfig)
    {
        if (!unitRulesField.HasField(subUnitConfig.fieldName))
            continue;

        ConfigTable subUnitField = unitRulesField.GetField(subUnitConfig.fieldName).GetAsTable();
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

    if (unitRulesField.HasField(UNIT_DEFINITIONS_FIELD))
    {
        unitRulesField.GetField(UNIT_DEFINITIONS_FIELD).GetAsTable().Each(
            [&result, &unitInfo](const std::string& name, ConfigField& def) {
                if (def.GetType() == ConfigFieldType::STRING)
                    result.definitions[name] = def.GetAsString();
                else if (def.GetType() == ConfigFieldType::FLOAT)
                    result.definitions[name] = std::to_string(def.GetAsFloat());
                else if (def.GetType() == ConfigFieldType::INT)
                    result.definitions[name] = std::to_string(def.GetAsInt());
                else if (def.GetType() == ConfigFieldType::BOOL)
                    result.definitions[name] = def.GetAsBool() ? "true" : "false";
                else
                    throw BuildException("Invalid definition type for unit : " + unitInfo.unitName);
            });
    }

    if (unitRulesField.HasField(UNIT_UNDEFINITIONS_FIELD))
    {
        unitRulesField.GetField(UNIT_UNDEFINITIONS_FIELD)
            .GetAsTable().Each([&result](const std::string& name, ConfigField& undef) {
                result.undefinitions.push_back(undef.GetAsString());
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
            .targetName = unitInfo.targetName,
            .unitRootPath = subUnitDir,
            .unitRulesFilePath = subUnitDir / subUnitRulesFile,
            .systemTarget = unitInfo.systemTarget,
            .cpuArchitectureTarget = unitInfo.cpuArchitectureTarget,
            .environmentTarget = unitInfo.environmentTarget,
            .cpuTarget = unitInfo.cpuTarget,
            .toolchain = unitInfo.toolchain,
            .parentUnitName = unitInfo.unitName
        };
        managerUnitInfoToProcess[name] = subUnitInfo;
        ++it;
    }

    result.parentUnitName = unitInfo.parentUnitName;

    unitsRules[result.name] = result;

    if (result.parentUnitName.empty() && !CheckToolchainCompatibitity(result.name)) // Check toolchain compatibility for main units
        throw BuildException("Toolchain compatibility check failed for main unit '" + result.name + "'");

    for(const auto& [name, data] : managerUnitInfoToProcess)
        ProcessUnit(data);

    return result;
}

bool ProjectUnitsManager::Process()
{
    isInititalized = true;
    return unprocessedUnits.empty();
}

TargetConfig ProjectUnitsManager::GetUnitConfigTarget(const std::string& unitName) const
{
    auto rules = GetUnitRules(unitName);
    if (rules.parentUnitName.empty())
    {
        auto targetConfig = buildConfigManager.GetUnitConfig(rules.unitType).targetConfig;
        if (!targetConfig.has_value())
            throw BuildException("Unit '" + unitName + "' is a main unit and doesn't have a target config");
        return targetConfig.value();
    }

    return GetUnitConfigTarget(rules.parentUnitName);
}

bool ProjectUnitsManager::CheckToolchainCompatibitity(const std::string& unit) const
{
    UnitRules rules = GetUnitRules(unit);

    unsigned int stopCount = 255;
    while (!rules.parentUnitName.empty())
    {
        if (stopCount-- == 0)
            throw BuildException("Toolchain compatibility check exceeded maximum depth for unit '" + unit + "'");

        rules = GetUnitRules(rules.parentUnitName);
    }

    std::string currentToolchain = rules.target.toolchain;

    std::filesystem::path buildMetaFile = rules.GetBuildMetaFile();
    if (!std::filesystem::exists(buildMetaFile)) // No previous toolchain information available so assume compatibility (generally first build)
        return true;

    OBT::MetaFileHelper metaFileHelper(buildMetaFile);
    std::string previousToolchain = metaFileHelper.GetMetaDataValue("TOOLCHAIN");

    if (previousToolchain.empty() || currentToolchain.empty()) // No previous toolchain information available so assume compatibility
        return true;
    
    if (previousToolchain != currentToolchain)
        return false;

    return true;
}
