#pragma once

#include <string>
#include <unordered_map>
#include <filesystem>
#include <vector>

namespace OBT
{
    struct SubUnitsData
    {
        std::string unitName;
        std::string unitType;

        bool bCompile;
    };

    enum class ModuleType
    {
        REGULAR,
        TEST,
        EXECUTABLE_TEST
    };

    struct UnitModuleData
    {
        std::string moduleName;

        ModuleType moduleType;
    };

    struct TargetInfo
    {
        std::string targetName;

        std::string cpuArchitecture;
        std::string system; 
        std::string environment;
        std::string cpu;

        std::string toolchain;

        std::unordered_map<std::string, std::string> targetProperties;
    };

    struct UnitRules
    {
        std::string name;
        std::string unitType;
        std::filesystem::path unitRootPath;
        std::filesystem::path unitRulesFilePath;

        
        std::vector<std::string> undefinitions;
        std::unordered_map<std::string, std::string> definitions;

        std::unordered_map<std::string, UnitModuleData> modules;
        std::unordered_map<std::string, SubUnitsData> dependencyUnits;

        TargetInfo target;

        std::filesystem::path GetBuildDirectory() const 
        {
            return unitRootPath / "Build" / target.targetName / target.system / (target.cpuArchitecture + (!target.environment.empty() ? "-" + target.environment : ""));
        }

        std::filesystem::path GetTestBuildDirectory() const
        {
            return GetBuildDirectory() / "UnitTests";
        }

        std::filesystem::path GetBuildMetaFile() const
        {
            return GetBuildDirectory() / "build.meta";
        }

        std::string parentUnitName; // Optional, used for sub-units to reference their parent unit 
    };

    class IUnitManager
    {
    public:
        virtual ~IUnitManager() = default;

        virtual UnitRules GetMainUnitRules() const = 0;

        /**
         * @brief Get the Unit Rules object
         * 
         * @throw BuildException The unit doesn't exist
         * @param unitName 
         * @return UnitRules 
         */
        virtual UnitRules GetUnitRules(const std::string& unitName) const = 0;

        virtual std::unordered_map<std::string, UnitRules> GetAllUnitRules() const = 0;

    };
}