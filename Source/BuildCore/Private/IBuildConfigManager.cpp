#include "IBuildConfigManager.hpp"

#include "StringHelper.hpp"

using namespace OBT;

std::filesystem::path ModuleConfig::GetRealModuleRulesFileName(const std::string& moduleName) const
{
    return ResolveStringVariable(moduleRulesFileName, "ModuleName", moduleName);
}

std::string ModuleConfig::GetRealModuleRulesFieldName(const std::string& moduleName) const
{
    return ResolveStringVariable(moduleRulesFileName, "ModuleName", moduleName);
}


std::filesystem::path TargetConfig::GetRealTargetRulesFilePath(const std::string& targetName) const
{
    return targetDir / ResolveStringVariable(targetRulesFileName, "TargetName", targetName);
}

std::string TargetConfig::GetRealTargetRulesFieldName(const std::string& targetName) const
{
    return ResolveStringVariable(targetRulesFileName, "TargetName", targetName);
}