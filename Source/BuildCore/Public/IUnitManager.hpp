#pragma once

#include <string>
#include <unordered_map>
#include <filesystem>

namespace OBT
{
    struct SubUnitsData
    {
        std::string unitName;
        std::string unitType;

        bool bCompile;
    };

    struct UnitModuleData
    {
        std::string moduleName;
    };


    struct UnitRules
    {
        std::string name;
        std::string unitType;
        std::filesystem::path unitRootPath;
        std::filesystem::path unitRulesFilePath;
        std::unordered_map<std::string, UnitModuleData> modules;
        std::unordered_map<std::string, SubUnitsData> dependencyUnits;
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