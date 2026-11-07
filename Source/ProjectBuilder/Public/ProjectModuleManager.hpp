#pragma once

#include "IModuleManager.hpp"
#include "IUnitManager.hpp"

#include <filesystem>
#include <string>
#include <unordered_map>

namespace OBT
{
    class IBuildConfigManager;
    class IUnitManager;
    class IConfigReaderFactory;
    struct UnitRules;

    class ProjectModuleManager : public IModuleManager
    {
    public:
        ProjectModuleManager(
            const std::string& mainUnit,
            const IConfigReaderFactory& configReaderFactory,
            const IBuildConfigManager& buildConfigManager, 
            const IUnitManager& unitManager, 
            const std::vector<std::filesystem::path>& scriptToReadBefore, 
            bool bIncludeUnitTests);

        virtual ModuleRules GetModuleRules(const std::string& moduleName) const override;
        virtual std::unordered_set<std::string> GetModuleNames() const override;

        void AddUnitModules(const std::string& unitName);
        
    protected:
        ModuleRules ReadModuleRules(const UnitRules& unitRules, const std::string& moduleName) const;

    protected:
        const std::string mainUnit;
        const IConfigReaderFactory& configReaderFactory;
        const IBuildConfigManager& buildConfigManager; 
        const IUnitManager& unitManager;
        std::vector<std::filesystem::path> scriptToReadBefore;

        bool bIncludeUnitTests;

        std::unordered_map<std::string, ModuleRules> modulesRules;
        std::unordered_set<std::string> alreadyAddedUnits{};

    };
}