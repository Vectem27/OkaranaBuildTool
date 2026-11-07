#pragma once

#include <filesystem>
#include <string>
#include <vector>
#include <optional>

namespace OBT
{
    struct ModuleConfig
    {
        std::vector<std::filesystem::path> moduleDirs;
        std::string moduleRulesFileName;
        std::string moduleRulesFieldName;

        std::optional<std::vector<std::filesystem::path>> unitTestModuleDirs;


        std::vector<std::filesystem::path> GetRealModuleDirectories(const std::string& moduleName) const;
        std::filesystem::path GetRealModuleRulesFileName(const std::string& moduleName) const;
        std::string GetRealModuleRulesFieldName(const std::string& moduleName) const;

        std::vector<std::filesystem::path> GetRealUnitTestsModuleDirectories(const std::string& moduleName) const;
    };

    struct TargetConfig
    {
        std::filesystem::path targetsDir;
        std::filesystem::path targetRulesFileName;
        std::string targetRulesFieldName;

        std::filesystem::path GetRealTargetRulesFilePath(const std::string& targetName) const;
        std::string GetRealTargetRulesFieldName(const std::string& targetName) const;
    };

    struct SubUnitConfig
    {
        std::filesystem::path subUnitDirectory;
        std::string unitType;
        std::string fieldName;
    };

    enum class UnitBuildType
    {
        EXECUTABLE,
        STATIC,
        SHARED
    };

    struct UnitConfig
    {
        std::string unitType;
        std::string unitRulesFileName;
        std::string unitRulesFieldName;

        std::filesystem::path buildDir;

        ModuleConfig modulesConfig;
        std::optional<TargetConfig> targetConfig;
        std::vector<SubUnitConfig> subUnitsConfig;

        UnitBuildType buildType;

        std::string GetRealUnitRulesFileName(const std::string& unitName) const;
        std::string GetRealUnitRulesFieldName(const std::string& unitName) const;
        std::string GetRealBuildDir(const std::string& targetName) const;
    };

    class IBuildConfigManager
    {
    public:
        virtual ~IBuildConfigManager() = default;
        virtual UnitConfig GetUnitConfig(const std::string& unitType) const = 0;
    };
}