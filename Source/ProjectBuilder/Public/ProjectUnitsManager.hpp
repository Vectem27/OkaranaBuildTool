#pragma once

#include "IBuildConfigManager.hpp"
#include "IConfigReaderFactory.hpp"
#include "IUnitManager.hpp"
#include <string>
#include <unordered_map>

namespace OBT
{
    class IBuildConfigManager;
    class IConfigReaderFactory;

    struct ManagerUnitInfo
    {
        std::string unitName;
        std::string unitType;
        std::filesystem::path targetFilePath;
        std::string targetName;
        std::filesystem::path unitRootPath;
        std::filesystem::path unitRulesFilePath;

        std::string systemTarget;
        std::string cpuArchitectureTarget;
        std::string environmentTarget;
        std::string cpuTarget;

        std::string toolchain;

        std::string parentUnitName; // Optional, used for sub-units to reference their parent unit
    };

    class ProjectUnitsManager : public IUnitManager
    {
    public:
        /**
         * @brief Construct a new ProjectUnitsManager object
         *
         * @throw BuildException
         * @param buildConfigManager 
         * @param mainUnitConfig 
         */
        ProjectUnitsManager(
            const std::filesystem::path& configFilePath, 
            const IBuildConfigManager& buildConfigManager, 
            const IConfigReaderFactory& configReaderFactory, 
            const ManagerUnitInfo& mainUnitConfig);
        ~ProjectUnitsManager() = default;

        /**
         * @brief Add a new unit as a dependency
         * 
         * @throw BuildException
         * @param unitConfig 
         */
        void AddDependencyUnit(const ManagerUnitInfo& unitConfig);

        virtual UnitRules GetMainUnitRules() const override;
        virtual UnitRules GetUnitRules(const std::string& unitName) const override;
        virtual std::unordered_map<std::string, UnitRules> GetAllUnitRules() const override { return unitsRules; }

        virtual bool Process();
    protected:
        /**
        * @brief Fetch unit rules from its info.
        * 
        * @throw BuildException
        * @param unitInfo 
        * @return UnitRules 
        */
        virtual UnitRules ProcessUnit(const ManagerUnitInfo& unitInfo, bool bIsMainUnit = false);
        TargetConfig GetUnitConfigTarget(const std::string& unitName) const;

        /**
         * @brief Check if the toolchain of the specified unit is compatible with the current build configuration.
         * 
         * @param unit 
         * @return true If the toolchain is compatible with the current build configuration and previous compilation
         * @return false If the toolchain is not compatible with the current build configuration and previous compilation
         */
        bool CheckToolchainCompatibitity(const std::string& unit) const;
    private:
        std::filesystem::path configFilePath;
        const IBuildConfigManager& buildConfigManager;
        const IConfigReaderFactory& configReaderFactory;

        UnitRules cachedMainUnitRules;
        std::unordered_map<std::string, UnitRules> unitsRules;

        std::unordered_map<std::string, SubUnitsData> unprocessedUnits;

        bool isInititalized;
    };
};