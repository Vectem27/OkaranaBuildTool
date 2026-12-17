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
#include <algorithm>
#include <cctype>
#include <iostream>
#include <unordered_set>
#include <vector>

#define fs std::filesystem

using namespace OBT;

namespace
{
    std::string ToLower(std::string value)
    {
        std::transform(value.begin(), value.end(), value.begin(),
            [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
        return value;
    }

    fs::path ResolveSharedLibrary(
        const fs::path& moduleRoot,
        const std::string& targetSystem,
        const fs::path& sharedLibrary,
        const std::vector<fs::path>& libraryPaths,
        const std::string& moduleName)
    {
        const auto Resolve = [](const fs::path& path) {
            return fs::weakly_canonical(path).lexically_normal();
        };

        std::vector<fs::path> searchRoots;
        searchRoots.push_back(moduleRoot);
        for (const auto& libraryPath : libraryPaths)
            searchRoots.push_back(libraryPath.is_absolute() ? libraryPath : moduleRoot / libraryPath);

        if (sharedLibrary.is_absolute() || sharedLibrary.has_parent_path())
        {
            const fs::path candidate =
                sharedLibrary.is_absolute() ? sharedLibrary : moduleRoot / sharedLibrary;
            if (fs::is_regular_file(candidate))
                return Resolve(candidate);
            throw BuildException("Failed to find shared library '" + sharedLibrary.string() +
                "' for module '" + moduleName + "'");
        }

        if (sharedLibrary.has_extension())
        {
            const fs::path moduleCandidate = moduleRoot / sharedLibrary;
            if (fs::is_regular_file(moduleCandidate))
                return Resolve(moduleCandidate);

            std::unordered_set<fs::path> matches;
            for (const auto& libraryPath : libraryPaths)
            {
                const fs::path root =
                    libraryPath.is_absolute() ? libraryPath : moduleRoot / libraryPath;
                const fs::path candidate = root / sharedLibrary;
                if (fs::is_regular_file(candidate))
                    matches.insert(Resolve(candidate));
            }

            if (matches.size() == 1)
                return *matches.begin();
            if (matches.empty())
                throw BuildException("Failed to find shared library '" + sharedLibrary.string() +
                    "' for module '" + moduleName + "'");
            throw BuildException("Ambiguous shared library '" + sharedLibrary.string() +
                "' for module '" + moduleName + "'");
        }

        const std::string target = ToLower(targetSystem);
        const std::string name = sharedLibrary.filename().string();
        std::vector<std::string> exactNames;

        if (target == "windows")
        {
            exactNames.push_back(name + ".dll");
        }
        else if (target == "linux")
        {
            exactNames.push_back("lib" + name + ".so");
            exactNames.push_back(name + ".so");
            if (name.starts_with("lib"))
                exactNames.push_back(name + ".so");
        }
        else if (target == "darwin" || target == "mac" || target == "macos")
        {
            exactNames.push_back("lib" + name + ".dylib");
            exactNames.push_back(name + ".dylib");
            if (name.starts_with("lib"))
                exactNames.push_back(name + ".dylib");
        }
        else
        {
            throw BuildException("Cannot resolve shared library '" + name +
                "' for unsupported target system '" + targetSystem + "'");
        }

        std::unordered_set<fs::path> matches;
        for (const auto& root : searchRoots)
        {
            if (!fs::is_directory(root))
                continue;

            for (const auto& exactName : exactNames)
            {
                const fs::path candidate = root / exactName;
                if (fs::is_regular_file(candidate))
                    matches.insert(Resolve(candidate));
            }

            if (target != "windows")
            {
                for (const auto& entry : fs::directory_iterator(root))
                {
                    if (!entry.is_regular_file())
                        continue;

                    const std::string fileName = entry.path().filename().string();
                    for (const auto& exactName : exactNames)
                    {
                        if (fileName.starts_with(exactName + "."))
                            matches.insert(Resolve(entry.path()));
                    }
                }
            }
        }

        if (matches.size() == 1)
            return *matches.begin();
        if (matches.empty())
            throw BuildException("Failed to find shared library '" + sharedLibrary.string() +
                "' for module '" + moduleName + "'");
        throw BuildException("Ambiguous shared library '" + sharedLibrary.string() +
            "' for module '" + moduleName + "'");
    }
}

ProjectModuleManager::ProjectModuleManager(
    const std::string& mainUnit,
    const IConfigReaderFactory& configReaderFactory,
    const IBuildConfigManager& buildConfigManager, 
    const IUnitManager& unitManager, 
    const std::vector<fs::path>& scriptToReadBefore,
    bool bIncludeUnitTests)
    : mainUnit(mainUnit), configReaderFactory(configReaderFactory), 
      buildConfigManager(buildConfigManager), unitManager(unitManager), scriptToReadBefore(scriptToReadBefore), bIncludeUnitTests(bIncludeUnitTests)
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
    if (alreadyAddedUnits.contains(unit))
        return;
    alreadyAddedUnits.insert(unit);

    UnitRules unitRules = unitManager.GetUnitRules(unit);

    const std::unordered_set<ModuleType> unitTestModuleTypes = { ModuleType::TEST, ModuleType::EXECUTABLE_TEST };

    for(const auto& [modName, modInfo] : unitRules.modules)
    {   
        if (!bIncludeUnitTests && unitTestModuleTypes.contains(modInfo.moduleType))
            continue;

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
    const std::string MODULE_FILE_TO_IGNORE_FIELD = "FileToIgnore";
    const std::string MODULE_PUBLIC_DEP_FIELD = "PublicDependencies";
    const std::string MODULE_PRIVATE_DEP_FIELD = "PrivateDependencies";
    const std::string MODULE_CODE_DIRS_FIELD = "CodeDirectories";
    const std::string MODULE_LIBRARIES_FIELD = "Libraries";
    const std::string MODULE_SHARED_LIBRARIES_FIELD = "SharedLibraries";
    const std::string MODULE_LIBRARIES_PATH_FIELD = "LibraryPaths";
    const std::string MODULE_PUBLIC_DEFINITIONS_FIELD = "PublicDefinitions";
    const std::string MODULE_PRIVATE_DEFINITIONS_FIELD = "PrivateDefinitions";
    const std::string MODULE_PUBLIC_UNDEFINITIONS_FIELD = "PublicUndefinitions";
    const std::string MODULE_PRIVATE_UNDEFINITIONS_FIELD = "PrivateUndefinitions";

    const std::string MODULE_EXPORT_ALL = "ExportAll";

    ModuleRules result;
    result.name = moduleName;
    result.unitName = unitRules.name;

    auto configReader = std::unique_ptr<IConfigReader>(configReaderFactory.CreateConfigReader());


    configReader->AddField("ScriptType", ConfigField("ModuleRead"));
    configReader->AddField("UnitRoot", ConfigField(unitRules.unitRootPath.string()));
    configReader->AddField("BuildOutputDirectory", ConfigField(unitRules.GetBuildDirectory().string()));


    for (const auto& script : scriptToReadBefore)
        configReader->Read(script);

    UnitConfig unitConfig = buildConfigManager.GetUnitConfig(unitRules.unitType);
    auto moduleDirectories = unitConfig.modulesConfig.GetRealModuleDirectories(moduleName);
    if (bIncludeUnitTests)
    {
        auto unitTestsModuleDirectories = unitConfig.modulesConfig.GetRealUnitTestsModuleDirectories(moduleName);
        moduleDirectories.insert(moduleDirectories.end(), unitTestsModuleDirectories.begin(), unitTestsModuleDirectories.end());
    }
    const fs::path moduleFileName = unitConfig.modulesConfig.GetRealModuleRulesFileName(moduleName);

    fs::path moduleRootPath;
    fs::path moduleRulesFilePath;

    if (USE_MODULE_RECURSIVE_SEARCH)
    {
        for (const auto& moduleDirectory : moduleDirectories)
        {
            moduleRulesFilePath = FindRelativePath(unitRules.unitRootPath / moduleDirectory, moduleFileName);
            if (!moduleRulesFilePath.empty())
            {
                moduleRootPath = moduleRulesFilePath.parent_path();
                break;
            }
        }
    }
    else 
    {
        for (const auto& moduleDirectory : moduleDirectories)
        {
            moduleRulesFilePath = unitRules.unitRootPath / moduleDirectory / moduleFileName;
            if (fs::exists(moduleRulesFilePath))
            {
                moduleRootPath = moduleRulesFilePath.parent_path();
                break;
            }
        }
    }

    if (!fs::is_directory(moduleRootPath))
        throw BuildException("Failed to find module : " + moduleName);

    if (!fs::is_regular_file(moduleRulesFilePath))
        throw BadFileException("Bad module rules file : " + moduleName);

    result.rootDir = moduleRootPath;

    // Execute and explore the script

    configReader->AddField("ModuleRoot", ConfigField(moduleRootPath.string()));

    const std::string moduleRulesFieldName = unitConfig.modulesConfig.GetRealModuleRulesFieldName(moduleName);
    
    configReader->Read(moduleRulesFilePath);

    ConfigTable moduleField = configReader->GetField(moduleRulesFieldName).GetAsTable();

    moduleField.GetField(MODULE_CODE_DIRS_FIELD).GetAsTable().Each([&result](const std::string&, ConfigField& codeDir){
        result.codeDirectories.push_back(codeDir.GetAsString());
    });
    
    if (moduleField.HasField(MODULE_FILE_TO_IGNORE_FIELD))
    {
        moduleField.GetField(MODULE_FILE_TO_IGNORE_FIELD).GetAsTable().Each([&result](const std::string&, ConfigField& file){
            result.fileToIgnore.push_back(file.GetAsString());
        });
    }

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

    if (moduleField.HasField(MODULE_LIBRARIES_FIELD))
    {
        moduleField.GetField(MODULE_LIBRARIES_FIELD).GetAsTable().Each([&result](const std::string&, ConfigField& lib){
            result.librariesToLink.push_back(lib.GetAsString());
        });
    }

    if (moduleField.HasField(MODULE_LIBRARIES_PATH_FIELD))
    {
        moduleField.GetField(MODULE_LIBRARIES_PATH_FIELD).GetAsTable().Each([&result](const std::string&, ConfigField& libPath){
            result.additionalLibrariesPaths.push_back(libPath.GetAsString());
        });
    }

    if (moduleField.HasField(MODULE_SHARED_LIBRARIES_FIELD))
    {
        moduleField.GetField(MODULE_SHARED_LIBRARIES_FIELD).GetAsTable().Each(
            [&](const std::string&, ConfigField& lib){
            result.sharedLibrariesToCopy.push_back(ResolveSharedLibrary(
                moduleRootPath,
                unitRules.target.system,
                lib.GetAsString(),
                result.additionalLibrariesPaths,
                moduleName));
        });
    }

    if (moduleField.HasField(MODULE_EXPORT_ALL))
        result.bExportAll = moduleField.GetField(MODULE_EXPORT_ALL).GetAsBool();

    if (moduleField.HasField(MODULE_PUBLIC_DEFINITIONS_FIELD))
    {
        moduleField.GetField(MODULE_PUBLIC_DEFINITIONS_FIELD).GetAsTable().Each([&result, &moduleName](const std::string& name, ConfigField& def){
            if (def.GetType() == ConfigFieldType::STRING)
                result.publicDefinitions[name] = def.GetAsString();
            else if (def.GetType() == ConfigFieldType::FLOAT)
                result.publicDefinitions[name] = std::to_string(def.GetAsFloat());
            else if (def.GetType() == ConfigFieldType::INT)
                result.publicDefinitions[name] = std::to_string(def.GetAsInt());
            else if (def.GetType() == ConfigFieldType::BOOL)
                result.publicDefinitions[name] = def.GetAsBool() ? "true" : "false";
            else
                throw BuildException("Invalid definition type for module : " + moduleName);

        });

    }
    
    if (moduleField.HasField(MODULE_PRIVATE_DEFINITIONS_FIELD))
    {
        moduleField.GetField(MODULE_PRIVATE_DEFINITIONS_FIELD).GetAsTable().Each([&result, &moduleName](const std::string& name, ConfigField& def){
            if (def.GetType() == ConfigFieldType::STRING)
                result.privateDefinitions[name] = def.GetAsString();
            else if (def.GetType() == ConfigFieldType::FLOAT)
                result.privateDefinitions[name] = std::to_string(def.GetAsFloat());
            else if (def.GetType() == ConfigFieldType::INT)
                result.privateDefinitions[name] = std::to_string(def.GetAsInt());
            else if (def.GetType() == ConfigFieldType::BOOL)
                result.privateDefinitions[name] = def.GetAsBool() ? "true" : "false";
            else
                throw BuildException("Invalid private definition type for module : " + moduleName);
        });
    }

    if (moduleField.HasField(MODULE_PUBLIC_UNDEFINITIONS_FIELD))
    {
        moduleField.GetField(MODULE_PUBLIC_UNDEFINITIONS_FIELD).GetAsTable().Each([&result](const std::string&, ConfigField& undef){
            result.publicUndefinitions.push_back(undef.GetAsString());
        });
    }

    if (moduleField.HasField(MODULE_PRIVATE_UNDEFINITIONS_FIELD))
    {
        moduleField.GetField(MODULE_PRIVATE_UNDEFINITIONS_FIELD).GetAsTable().Each([&result](const std::string&, ConfigField& undef){
            result.privateUndefinitions.push_back(undef.GetAsString());
        });
    }

    return result;
}

