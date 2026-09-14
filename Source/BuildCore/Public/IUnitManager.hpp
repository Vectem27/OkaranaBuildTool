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
        std::unordered_map<std::string, UnitModuleData> modules;
        std::unordered_map<std::string, SubUnitsData> subUnits;
    };

    class IUnitManager
    {
    public:
        virtual ~IUnitManager() = default;

        virtual UnitRules GetMainUnitRules() = 0;

        /**
         * @brief Get the Unit Rules object
         * 
         * @throw BuildException The unit doesn't exist
         * @param unitName 
         * @return UnitRules 
         */
        virtual UnitRules GetUnitRules(const std::string& unitName) = 0;
    };
}