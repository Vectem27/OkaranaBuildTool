#pragma once

#include "BuildTask.hpp"
#include "BuildTaskManager.hpp"
#include "IModuleManager.hpp"
#include "NativeArtifact.hpp"
#include <functional>
#include <string_view>
#include <unordered_set>
#include <vector>
#include <filesystem>

namespace OBT
{
    struct ModuleBuildPlan
    {
        std::string moduleName;
        std::unordered_set<NativeArtifact> requiredArtifacts;
        std::unordered_set<NativeArtifact> producedArtifacts;

        std::vector<BuildTaskId> buildTasks;
    };

    struct NativeFileCompilationRequest
    {
        std::filesystem::path sourceFile;
        std::string fileType;
        std::string language;
    };

    class NativeModuleBuildPlanner
    {
    public:
        NativeModuleBuildPlanner(
            const std::filesystem::path& buildOutputDirectory, 
            IModuleManager& moduleManager,
            BuildTaskManager& buildTaskManager
        );

        ModuleBuildPlan PlanModuleBuild(std::string_view moduleName) const;

    protected:
        std::vector<NativeFileCompilationRequest> GatherModuleFiles(const std::string& moduleName) const;

    private:
        std::filesystem::path buildOutputDirectory;
        IModuleManager& moduleManager;
        BuildTaskManager& buildTaskManager;

        using RequestGenerator = std::function<NativeFileCompilationRequest(const std::filesystem::path &)>;
        std::unordered_map<std::string, RequestGenerator> fileCompilRequestGeneratorByFileExtension;
    };
}