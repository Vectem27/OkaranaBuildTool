#pragma once

#include "IBuildConfigManager.hpp"
#include "IConfigReaderFactory.hpp"

namespace OBT
{
    class ConfigField;

    class ProjectBuildManager : public IBuildConfigManager
    {
    public:
        ProjectBuildManager(IConfigReaderFactory& configReaderFactory, const std::filesystem::path& configFilePath);

        virtual UnitConfig GetUnitConfig(const std::string& unitType) const override;

    protected:
        UnitConfig ParseUnitTypeConfig(const ConfigField& unitTypeTable);

    private:
        std::vector<UnitConfig> unitConfigs;
    };
}