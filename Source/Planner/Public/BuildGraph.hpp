#pragma once

#include "BuildTask.hpp"
#include <functional>
#include <queue>
#include <stdexcept>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace OBT
{
    class BuildGraph
    {
    public:
        BuildTaskId AddTask(BuildTask task)
        {
            for (const auto& output : task.outputArtifacts)
            {
                auto it = artifactProducers.find(output.path);
                if (it != artifactProducers.end() && it->second != task.id)
                    throw std::invalid_argument("Artifact '" + output.path.string() + "' already has a producer.");
            }

            auto existing = tasks.find(task.id);
            if (existing != tasks.end())
            {
                for (const auto& output : existing->second.outputArtifacts)
                    artifactProducers.erase(output.path);
            }

            tasks[task.id] = task;
            for (const auto& output : task.outputArtifacts)
                artifactProducers[output.path] = task.id;
            return task.id;
        }

        const BuildTask& GetTask(BuildTaskId id) const
        {
            auto it = tasks.find(id);
            if (it == tasks.end())
                throw std::invalid_argument("Build task not found.");
            return it->second;
        }

        std::unordered_set<BuildTaskId> GetDependencies(BuildTaskId id) const
        {
            std::unordered_set<BuildTaskId> dependencies;
            const auto& task = GetTask(id);
            for (const auto& input : task.inputArtifacts)
            {
                auto it = artifactProducers.find(input.path);
                if (it != artifactProducers.end())
                    dependencies.insert(it->second);
            }
            return dependencies;
        }

        std::unordered_set<BuildTaskId> GetDependents(BuildTaskId id) const
        {
            std::unordered_set<BuildTaskId> dependents;
            for (const auto& [taskId, task] : tasks)
            {
                for (const auto& input : task.inputArtifacts)
                {
                    auto it = artifactProducers.find(input.path);
                    if (it != artifactProducers.end() && it->second == id)
                    {
                        dependents.insert(taskId);
                        break;
                    }
                }
            }
            return dependents;
        }

        std::vector<BuildTaskId> GetExecutionOrder() const
        {
            std::vector<BuildTaskId> order;
            std::unordered_map<BuildTaskId, std::size_t> inDegree;
            std::unordered_map<BuildTaskId, std::vector<BuildTaskId>> dependents;

            for (const auto& [taskId, task] : tasks)
            {
                const auto dependencies = GetDependencies(taskId);
                inDegree[taskId] = dependencies.size();
                for (BuildTaskId dependency : dependencies)
                    dependents[dependency].push_back(taskId);
            }

            std::priority_queue<BuildTaskId, std::vector<BuildTaskId>, std::greater<BuildTaskId>> zeroInDegree;
            for (const auto& [taskId, degree] : inDegree)
                if (degree == 0)
                    zeroInDegree.push(taskId);

            while (!zeroInDegree.empty())
            {
                BuildTaskId taskId = zeroInDegree.top();
                zeroInDegree.pop();
                order.push_back(taskId);

                for (BuildTaskId dependent : dependents[taskId])
                {
                    if (--inDegree[dependent] == 0)
                        zeroInDegree.push(dependent);
                }
            }

            if (order.size() != tasks.size())
                throw std::runtime_error("Cyclic dependency detected.");

            return order;
        }

    private:
        std::unordered_map<BuildTaskId, BuildTask> tasks;

        std::unordered_map<
            std::filesystem::path,
            BuildTaskId
        > artifactProducers;
    };
}
