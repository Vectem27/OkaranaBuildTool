#include "ProjectDependencyScheduler.hpp"

#include <algorithm>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <functional>

using namespace OBT;

void ProjectDependencyScheduler::AddNode(const std::string& name)
{
    nodes.insert(name);
}

void ProjectDependencyScheduler::RemoveNode(const std::string& name)
{
    nodes.erase(name);

    // Remove node dependencies
    nodeDependencies.erase(
        std::remove_if(nodeDependencies.begin(), nodeDependencies.end(),
            [&](const std::pair<std::string, std::string>& dep)
            {
                return dep.first == name;
            }),
        nodeDependencies.end());
}

void ProjectDependencyScheduler::AddDependency(const std::string& node, const std::string& dependency)
{
    nodeDependencies.push_back({node, dependency});
}

struct ReducedGraph
{
    std::vector<std::vector<size_t>> components;
    std::vector<std::vector<size_t>> dependencies;
};

ReducedGraph ConstructGroups(const std::vector<std::string>& nodes,
    const std::vector<std::pair<std::string, std::string>>& dependencies)
{
    const size_t nodeCount = nodes.size();

    std::unordered_map<std::string, size_t> nodesIndices;
    nodesIndices.reserve(nodeCount);

    for (size_t i = 0; i < nodeCount; ++i)
        nodesIndices.emplace(nodes[i], i);

    std::vector<std::vector<size_t>> graph(nodeCount);

    for (const auto& [node, dependency] : dependencies)
    {
        auto nodeIt = nodesIndices.find(node);
        auto dependencyIt = nodesIndices.find(dependency);

        if (nodeIt == nodesIndices.end() ||
            dependencyIt == nodesIndices.end())
            continue;

        graph[nodeIt->second].push_back(dependencyIt->second);
    }

    // Tarjan
    std::vector<size_t> indices(nodeCount, SIZE_MAX);
    std::vector<size_t> lowLinks(nodeCount);
    std::vector<bool> onStack(nodeCount, false);
    std::vector<size_t> stack;

    size_t nextIndex = 0;

    ReducedGraph result;

    std::vector<size_t> componentOf(nodeCount, SIZE_MAX);

    std::function<void(size_t)> strongConnect =
        [&](size_t vertex)
    {
        indices[vertex] = nextIndex;
        lowLinks[vertex] = nextIndex;
        ++nextIndex;

        stack.push_back(vertex);
        onStack[vertex] = true;

        for (size_t dependency : graph[vertex])
        {
            if (indices[dependency] == SIZE_MAX)
            {
                strongConnect(dependency);

                lowLinks[vertex] =
                    std::min(lowLinks[vertex], lowLinks[dependency]);
            }
            else if (onStack[dependency])
            {
                lowLinks[vertex] =
                    std::min(lowLinks[vertex], indices[dependency]);
            }
        }

        if (lowLinks[vertex] != indices[vertex])
            return;

        std::vector<size_t> component;

        while (true)
        {
            size_t member = stack.back();
            stack.pop_back();

            onStack[member] = false;

            componentOf[member] = result.components.size();
            component.push_back(member);

            if (member == vertex)
                break;
        }

        result.components.push_back(std::move(component));
    };

    for (size_t i = 0; i < nodeCount; ++i)
    {
        if (indices[i] == SIZE_MAX)
            strongConnect(i);
    }

    // Build condensed graph
    result.dependencies.resize(result.components.size());

    std::vector<std::unordered_set<size_t>> uniqueDependencies(
        result.components.size());

    for (size_t node = 0; node < nodeCount; ++node)
    {
        size_t component = componentOf[node];

        for (size_t dependency : graph[node])
        {
            size_t dependencyComponent = componentOf[dependency];

            if (component == dependencyComponent)
                continue;

            uniqueDependencies[component].insert(dependencyComponent);
        }
    }

    for (size_t component = 0;
            component < uniqueDependencies.size();
            ++component)
    {
        result.dependencies[component].assign(
            uniqueDependencies[component].begin(),
            uniqueDependencies[component].end());
    }

    return result;
}

std::vector<std::vector<std::string>> TopologicalSort(
    const ReducedGraph& graph,
    const std::vector<std::string>& nodes)
{
    const size_t componentCount = graph.components.size();

    std::vector<size_t> dependencyCount(componentCount, 0);
    std::vector<std::vector<size_t>> dependents(componentCount);

    for (size_t component = 0; component < componentCount; ++component)
    {
        dependencyCount[component] = graph.dependencies[component].size();

        for (size_t dependency : graph.dependencies[component])
            dependents[dependency].push_back(component);
    }

    std::vector<size_t> ready;

    for (size_t component = 0; component < componentCount; ++component)
    {
        if (dependencyCount[component] == 0)
            ready.push_back(component);
    }

    std::vector<std::vector<std::string>> result;

    while (!ready.empty())
    {
        std::vector<size_t> current = std::move(ready);
        ready.clear();

        std::vector<std::string> group;

        for (size_t component : current)
        {
            for (size_t node : graph.components[component])
                group.push_back(nodes[node]);

            for (size_t dependent : dependents[component])
            {
                --dependencyCount[dependent];

                if (dependencyCount[dependent] == 0)
                    ready.push_back(dependent);
            }
        }

        result.push_back(std::move(group));
    }

    return result;
}

std::vector<std::vector<std::string>> ProjectDependencyScheduler::Schedule()
{
    std::vector<std::string> vecNodes;
    vecNodes.reserve(nodes.size());
    for(const auto& mod : nodes)
        vecNodes.emplace_back(mod);

    ReducedGraph rg = ConstructGroups(vecNodes, nodeDependencies);

    return TopologicalSort(rg, vecNodes);
}
