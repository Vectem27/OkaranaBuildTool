#pragma once

#include "BuildGraph.hpp"
#include "BuildTaskManager.hpp"
#include "PlannerException.hpp"
#include <memory>
namespace OBT
{
    class BuildScheduler
    {
    public:
        BuildScheduler(BuildTaskManager& buildTaskManager)
            : buildTaskManager(buildTaskManager)
        {}

        ~BuildScheduler() = default;

        /**
         * @brief Schedules the build by constructing the build graph and determining the execution order of tasks.
         * @throws PlannerException if the build graph cannot be constructed or if there are cyclic dependencies among tasks.
         */
        void ScheduleBuild()
        {
            buildGraph = std::make_unique<BuildGraph>();

            auto tasks = buildTaskManager.GetAllBuildTasks();
            for (auto& task : tasks)
                buildGraph->AddTask(task);

            executionOrder = buildGraph->GetExecutionOrder();
        }

        /**
         * @brief Executes the scheduled build tasks in the determined execution order.
         * @throws PlannerException if the build graph is not scheduled or if any build task fails to execute.
         */
        void ExecuteBuild()
        {
            if (!buildGraph)
                throw PlannerException("Build graph is not scheduled");

            for (auto taskId : executionOrder)
            {
                bool bSuccess = buildTaskManager.ExecuteBuildTask(taskId);
                if (!bSuccess)
                    throw PlannerException("Failed to execute build task " + std::to_string(taskId));
            }
        }

    private:
        BuildTaskManager& buildTaskManager;
        std::unique_ptr<BuildGraph> buildGraph{ nullptr };
        std::vector<BuildTaskId> executionOrder;
    };
}