#pragma once

#include <string>
#include <unordered_set>
#include <vector>

namespace OBT
{
    struct ModuleRules
    {
        std::string name;
        
        std::vector<std::string> publicIncludePaths;
        std::vector<std::string> privateIncludePaths;

        std::vector<std::string> publicDependencies;
        std::vector<std::string> privateDependencies;
    };

    class IModuleManager
    {
    public:
        virtual ~IModuleManager() = default;

        virtual ModuleRules GetModuleRules(const std::string& moduleName) const = 0;
        virtual std::unordered_set<std::string> GetModuleNames() const = 0;
    };
}