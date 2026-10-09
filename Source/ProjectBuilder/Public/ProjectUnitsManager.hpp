#pragma once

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
        virtual UnitRules ProcessUnit(const ManagerUnitInfo& unitInfo);
        virtual std::unordered_map<std::string, std::string> ReadTargetProperties(const std::filesystem::path& targetFile, const std::string& targetFieldName) const;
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