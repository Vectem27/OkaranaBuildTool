#include "ProjectBuilder.hpp"
#include <stdexcept>

ProjectBuilder::ProjectBuilder()
    : buildConfigManager(/* initialize appropriately */),
      unitManager(/* initialize appropriately */),
      moduleManager(/* initialize appropriately */)
{
}

ProjectBuilder::~ProjectBuilder()
{
}


void ProjectBuilder::BuildUnit(std::string_view unitName, bool bForceRebuild, bool bDryRun)
{
    throw std::runtime_error("BuildUnit not implemented");
}

void ProjectBuilder::BuildUnitTests(std::string_view unitName, std::unordered_set<std::string> testsToBuild, bool bForceRebuild, bool bDryRun)
{
    throw std::runtime_error("BuildUnitTests not implemented");
}
