#pragma once

#include <string>
#include <unordered_set>
#include <vector>

namespace OBT 
{
    class ProjectDependencyScheduler
    {
    public:
        
        ProjectDependencyScheduler() = default;

        void AddNode(const std::string& name);
        void AddDependency(const std::string& node, const std::string& dependency);

        void RemoveNode(const std::string& name);

        std::unordered_set<std::string> GetNodes() const { return nodes; }

        /**
         * @brief Schedule the nodes
         * 
         * @return std::vector<std::vector<std::string>> The ordered grouped nodes
         */
        std::vector<std::vector<std::string>> Schedule();

    private:
        bool bCheckDependency;
        std::unordered_set<std::string> nodes;
        std::vector<std::pair<std::string, std::string>> nodeDependencies;
    };
}