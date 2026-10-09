#pragma once

#include "IBuildConfigManager.hpp"
#include "IConfigReaderFactory.hpp"

namespace OBT
{
    class ConfigTable;

    class ProjectBuildConfigManager : public IBuildConfigManager
    {
    public:
        ProjectBuildConfigManager(IConfigReaderFactory& configReaderFactory, const std::filesystem::path& configFilePath);

        virtual UnitConfig GetUnitConfig(const std::string& unitType) const override;

    protected:
        UnitConfig ParseUnitTypeConfig(const std::string& unitTypeName, const ConfigTable& unitTypeTable);
        SubUnitConfig ParseSubUnitConfig(const std::string& subUnitRuleName, const ConfigTable& subUnitsTable);

    private:
        std::vector<UnitConfig> unitConfigs;
        std::filesystem::path configFilePath;
    };
}