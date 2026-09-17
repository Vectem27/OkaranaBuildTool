#include "ProjectModuleManager.hpp"

#include "BuildException.hpp"
#include "CoreException.hpp"
#include "IBuildConfigManager.hpp"
#include "IModuleManager.hpp"
#include "IUnitManager.hpp"
#include "IConfigReaderFactory.hpp"
#include "IConfigReader.hpp"

#include "FileHelper.hpp"

#include <filesystem>
#include <iostream>
#include <unordered_set>

#define fs std::filesystem

using namespace OBT;

ProjectModuleManager::ProjectModuleManager(
    const std::string& mainUnit,
    const IConfigReaderFactory& configReaderFactory,
    const IBuildConfigManager& buildConfigManager, 
    const IUnitManager& unitManager, 
    const std::vector<fs::path>& scriptToReadBefore)
    : mainUnit(mainUnit), configReaderFactory(configReaderFactory), 
      buildConfigManager(buildConfigManager), unitManager(unitManager), scriptToReadBefore(scriptToReadBefore)
{
    AddUnitModules(mainUnit);
}

ModuleRules ProjectModuleManager::GetModuleRules(const std::string& moduleName) const
{
    try {
        return modulesRules.at(moduleName);
    } 
    catch (...) 
    {
        throw OutOfBoundException("Failed to acces module rules for : " + moduleName);
    } 
}

std::unordered_set<std::string> ProjectModuleManager::GetModuleNames() const
{
    std::unordered_set<std::string> keys;

    for (const auto& [key, value] : modulesRules)
        keys.insert(key);

    return keys;
}

void ProjectModuleManager::AddUnitModules(const std::string& unit)
{   
    static std::unordered_set<std::string> alreadyAddedUnits;
    if (alreadyAddedUnits.contains(unit))
        return;
    alreadyAddedUnits.insert(unit);

    UnitRules unitRules = unitManager.GetUnitRules(unit);

    for(const auto& [modName, modInfo] : unitRules.modules)
    {   
        std::cout << "Adding module '" << modName << "' as '" << unit << "' dependency" << std::endl;
        if (modulesRules.contains(modName))
            throw BuildException("Multiple modules with the same name : " + modName);

        ModuleRules modRules = ReadModuleRules(unitRules, modName);
        modulesRules[modName] = modRules;
    }

    for(const auto& [depName, depInfo] : unitRules.dependencyUnits)
        AddUnitModules(depName);
}

ModuleRules ProjectModuleManager::ReadModuleRules(const UnitRules& unitRules, const std::string& moduleName) const
{
    const bool USE_MODULE_RECURSIVE_SEARCH = true;

    const std::string MODULE_PUBLIC_INC_FIELD = "PublicIncludes";
    const std::string MODULE_PRIVATE_INC_FIELD = "PrivateIncludes";
    const std::string MODULE_PUBLIC_DEP_FIELD = "PublicDependencies";
    const std::string MODULE_PRIVATE_DEP_FIELD = "PrivateDependencies";
    const std::string MODULE_CODE_DIR_FIELD = "CodeDirectory";

    ModuleRules result;
    result.name = moduleName;

    auto configReader = std::unique_ptr<IConfigReader>(configReaderFactory.CreateConfigReader());

    for (const auto& script : scriptToReadBefore)
        configReader->Read(script);

    UnitConfig unitConfig = buildConfigManager.GetUnitConfig(unitRules.unitType);
    const fs::path moduleDirectory = unitConfig.modulesConfig.GetRealModuleDirectory(moduleName);
    const fs::path moduleFileName = unitConfig.modulesConfig.GetRealModuleRulesFileName(moduleName);

    fs::path moduleRootPath;
    fs::path moduleRulesFilePath;

    if (USE_MODULE_RECURSIVE_SEARCH)
    {
        moduleRulesFilePath = FindRelativePath(unitRules.unitRootPath / moduleDirectory, moduleFileName);
        moduleRootPath = moduleRulesFilePath.parent_path();
    }
    else 
    {
        moduleRulesFilePath = unitRules.unitRootPath / moduleDirectory / moduleFileName;
        moduleRootPath = moduleRulesFilePath.parent_path();
    }

    if (!fs::is_directory(moduleRootPath))
        throw BuildException("Failed to find module : " + moduleName);

    if (!fs::is_regular_file(moduleRulesFilePath))
        throw BadFileException("Bad module rules file : " + moduleName);

    result.rootDir = moduleRootPath;

    // Execute and explore the script

    const std::string moduleRulesFieldName = unitConfig.modulesConfig.GetRealModuleRulesFieldName(moduleName);
    
    configReader->Read(moduleRulesFilePath);

    ConfigTable moduleField = configReader->GetField(moduleRulesFieldName).GetAsTable();

    result.codeDir = moduleField.GetField(MODULE_CODE_DIR_FIELD).GetAsString();

    moduleField.GetField(MODULE_PUBLIC_INC_FIELD).GetAsTable().Each([&result](const std::string&, ConfigField& inc){
        result.publicIncludePaths.push_back(inc.GetAsString());
    });

    moduleField.GetField(MODULE_PRIVATE_INC_FIELD).GetAsTable().Each([&result](const std::string&, ConfigField& inc){
        result.privateIncludePaths.push_back(inc.GetAsString());
    });

    moduleField.GetField(MODULE_PUBLIC_DEP_FIELD).GetAsTable().Each([&result](const std::string&, ConfigField& dep){
        result.publicDependencies.push_back(dep.GetAsString());
    });

    moduleField.GetField(MODULE_PRIVATE_DEP_FIELD).GetAsTable().Each([&result](const std::string&, ConfigField& dep){
        result.privateDependencies.push_back(dep.GetAsString());
    });

    return result;
}
