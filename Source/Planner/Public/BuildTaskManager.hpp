#pragma once

#include "BuildTask.hpp"
#include <functional>
#include <stdexcept>
#include <unordered_map>
#include <unordered_set>
#include <vector>


namespace OBT
{

    struct BuildTaskRegistryInfo
    {
        std::unordered_set<NativeArtifact> inputArtifacts;
        std::unordered_set<NativeArtifact> outputArtifacts;

        /**
         * @brief Function to execute the build task.
         * 
         * @param areInputArtifactsDirty Indicates if any input artifacts are dirty.
         * @param outDirtyOutputArtifacts Set of output artifacts that are dirty.
         * @return true if the build task executed successfully, false otherwise.
         */
        std::function<bool(bool areInputArtifactsDirty, std::unordered_set<std::string>& outDirtyOutputArtifacts)> execute;
    };

    class BuildTaskManager
    {
    public:
        /**
         * @brief Registers a new build task with the specified information.
         * 
         * @param info The information of the build task to register.
         * @return BuildTask The registered build task object.
         */
        BuildTask RegisterBuildTask(const BuildTaskRegistryInfo& info)
        {
            if (info.inputArtifacts.empty() && info.outputArtifacts.empty())
                throw std::invalid_argument("Build task must have at least one input or output artifact.");

            if (!info.execute)
                throw std::invalid_argument("Build task must have an execute function.");

            tasks[nextTaskId] = info;

            return BuildTask{ 
                .id = nextTaskId++,
                .inputArtifacts = info.inputArtifacts,
                .outputArtifacts = info.outputArtifacts
            };
        }

        /**
         * @brief Get the build task with the specified ID.
         * 
         * @param taskId The ID of the build task to retrieve.
         * @return BuildTask 
         */
        BuildTask GetBuildTask(BuildTaskId taskId)
        {
            auto it = tasks.find(taskId);
            if (it == tasks.end())
                throw std::invalid_argument("Build task not found.");

            return BuildTask{
                .id = taskId,
                .inputArtifacts = it->second.inputArtifacts,
                .outputArtifacts = it->second.outputArtifacts
            };
        }

        /**
         * @brief Get the list of all registered build tasks.
         * 
         * @return std::vector<BuildTask> 
         */
        std::vector<BuildTask> GetAllBuildTasks()
        {
            std::vector<BuildTask> allTasks;
            for (const auto& [taskId, info] : tasks)
            {
                allTasks.push_back(BuildTask{
                    .id = taskId,
                    .inputArtifacts = info.inputArtifacts,
                    .outputArtifacts = info.outputArtifacts
                });
            }
            return allTasks;
        }

        /**
         * @brief Executes the specified build task.
         * 
         * @param taskId The ID of the build task to execute.
         * @return true if the build task executed successfully, false otherwise.
         */
        bool ExecuteBuildTask(BuildTaskId taskId)
        {
            auto it = tasks.find(taskId);
            if (it == tasks.end())
                throw std::invalid_argument("Build task not found.");

            auto& taskInfo = it->second;

            bool areDepArtifactsDirty = false;
            std::unordered_set<std::string> dirtyOutputArtifacts;

            for (const auto& dep : taskInfo.inputArtifacts)
            {
                if (IsArtifactDirty(dep.name))
                {
                    areDepArtifactsDirty = true;
                    break;
                }
            }

            bool result = taskInfo.execute(areDepArtifactsDirty, dirtyOutputArtifacts);

            for (const auto& artifact : taskInfo.outputArtifacts)
                SetArtifactDirty(artifact.name, dirtyOutputArtifacts.contains(artifact.name));

            if (!result)
                return false;

            return result;
        }

    protected:
        void SetArtifactDirty(const std::string& artifactPath, bool isDirty)
        {
            isArtifactDirtyMap[artifactPath] = isDirty;
        }

        bool IsArtifactDirty(const std::string& artifactPath) const
        {
            auto it = isArtifactDirtyMap.find(artifactPath);
            if (it == isArtifactDirtyMap.end())
                return true;
            return it->second;
        }

    private:
        uint32_t nextTaskId = 0;
        std::unordered_map<BuildTaskId, BuildTaskRegistryInfo> tasks;
        std::unordered_map<std::string, bool> isArtifactDirtyMap;
    };
}
