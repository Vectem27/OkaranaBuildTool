#pragma once

#include <string_view>
#include <unordered_set>

namespace OBT 
{
    class ProjectBuildConfigManager;
    class ProjectUnitsManager;
}



class ProjectBuilder
{
public:
    ProjectBuilder(
        OBT::ProjectBuildConfigManager& buildConfigManager,
        OBT::ProjectUnitsManager& unitManager,
        OBT::ProjectUnitsManager& moduleManager
    );
    ~ProjectBuilder();

    void BuildUnit(std::string_view unitName, bool bForceRebuild, bool bDryRun);
    void BuildUnitTests(std::string_view unitName, std::unordered_set<std::string> testsToBuild, bool bForceRebuild, bool bDryRun);

private:
    OBT::ProjectBuildConfigManager& buildConfigManager;
    OBT::ProjectUnitsManager& unitManager;
    OBT::ProjectUnitsManager& moduleManager;
};