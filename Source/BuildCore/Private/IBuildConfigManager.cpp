#include "IBuildConfigManager.hpp"

#include "StringHelper.hpp"
#include <vector>

using namespace OBT;

std::vector<std::filesystem::path> ModuleConfig::GetRealModuleDirectories(const std::string& moduleName) const
{
    std::vector<std::filesystem::path> res;
    for (const auto& moduleDir : moduleDirs)
        res.push_back(ResolveStringVariable(moduleDir.string(), "ModuleName", moduleName));
    return res;
}

std::vector<std::filesystem::path> ModuleConfig::GetRealUnitTestsModuleDirectories(const std::string& moduleName) const
{
    if (!unitTestModuleDirs.has_value())
        return {};

    std::vector<std::filesystem::path> res;
    for (const auto& moduleDir : unitTestModuleDirs.value())
        res.push_back(ResolveStringVariable(moduleDir.string(), "ModuleName", moduleName));
    return res;
}

std::filesystem::path ModuleConfig::GetRealModuleRulesFileName(const std::string& moduleName) const
{
    return ResolveStringVariable(moduleRulesFileName, "ModuleName", moduleName);
}

std::string ModuleConfig::GetRealModuleRulesFieldName(const std::string& moduleName) const
{
    return ResolveStringVariable(moduleRulesFieldName, "ModuleName", moduleName);
}


std::filesystem::path TargetConfig::GetRealTargetRulesFilePath(const std::string& targetName) const
{
    return targetsDir / ResolveStringVariable(targetRulesFileName.string(), "TargetName", targetName);
}

std::string TargetConfig::GetRealTargetRulesFieldName(const std::string& targetName) const
{
    return ResolveStringVariable(targetRulesFieldName, "TargetName", targetName);
}

std::string UnitConfig::GetRealUnitRulesFileName(const std::string& unitName) const
{
    return ResolveStringVariable(unitRulesFileName, "UnitName", unitName);
}
std::string UnitConfig::GetRealUnitRulesFieldName(const std::string& unitName) const
{
    return ResolveStringVariable(unitRulesFieldName, "UnitName", unitName);
}

std::string UnitConfig::GetRealBuildDir(const std::string& targetName) const
{
    return ResolveStringVariable(buildDir.string(), "TargetName", targetName);
}
