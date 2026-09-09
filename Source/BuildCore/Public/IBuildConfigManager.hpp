#pragma once

#include <filesystem>
#include <vector>
#include <optional>

namespace OBT
{
    struct ModuleConfig
    {
        std::filesystem::path moduleDir;
        std::string moduleRulesFileName;
        std::string moduleRulesFieldName;

        std::filesystem::path GetRealModuleDirectory(const std::string& moduleName) const;
        std::filesystem::path GetRealModuleRulesFileName(const std::string& moduleName) const;
        std::string GetRealModuleRulesFieldName(const std::string& moduleName) const;
    };

    struct TargetConfig
    {
        std::filesystem::path targetsDir;
        std::string targetRulesFileName;
        std::string targetRulesFieldName;

        std::filesystem::path GetRealTargetRulesFilePath(const std::string& targetName) const;
        std::string GetRealTargetRulesFieldName(const std::string& targetName) const;
    };

    struct SubUnitConfig
    {
        std::filesystem::path subUnitDirectory;
        std::string unitType;
        bool bRecursiveDir;
    };

    struct UnitConfig
    {
        std::string unitType;
        std::string unitFileName;
        std::string unitRulesFieldName;

        std::filesystem::path buildDir;

        ModuleConfig modulesConfig;
        std::optional<TargetConfig> targetConfig;
        std::vector<SubUnitConfig> subUnitsConfig;

    };

    class IBuildConfigManager
    {
    public:
        virtual ~IBuildConfigManager() = default;

        virtual UnitConfig GetUnitConfig(const std::string& unitType) const = 0;
    };
}