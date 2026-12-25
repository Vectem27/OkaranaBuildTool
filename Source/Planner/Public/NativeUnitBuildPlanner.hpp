#pragma once

#include "BuildTask.hpp"
#include "BuildTaskManager.hpp"
#include "IModuleManager.hpp"
#include "IUnitManager.hpp"
#include "NativeArtifact.hpp"
#include <string_view>
#include <unordered_set>
#include <vector>
#include <filesystem>

namespace OBT
{
    struct NativeUnitBuildPlan
    {
        std::string unitName;
        std::unordered_set<NativeArtifact> requiredArtifacts;
        std::unordered_set<NativeArtifact> producedArtifacts;

        std::vector<BuildTaskId> buildTasks;
    };

    class NativeUnitBuildPlanner
    {
    public:
        NativeUnitBuildPlanner(
            const std::filesystem::path& buildOutputDirectory, 
            IUnitManager& unitManager,
            IModuleManager& moduleManager,
            BuildTaskManager& buildTaskManager
        );

        NativeUnitBuildPlan PlanUnitBuild(std::string_view unitName, std::unordered_set<std::string> includedModules) const;

    protected:
        std::filesystem::path buildOutputDirectory;
        IModuleManager& moduleManager;
        IUnitManager& unitManager;
        BuildTaskManager& buildTaskManager;
    };
}