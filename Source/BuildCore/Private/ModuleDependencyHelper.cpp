#include "ModuleDependencyHelper.hpp"
#include "IModuleManager.hpp"

namespace OBT
{
    void ModuleDependencyHelper::ResolveDependencies(std::string_view inModuleName, std::unordered_set<std::string>& dependencies, bool bIncludeThisPrivateDependencies)
    {
        std::string moduleName(inModuleName);

        if (dependencies.contains(moduleName))
            return;

        dependencies.insert(moduleName);

        auto moduleRules = moduleManager.GetModuleRules(moduleName);

        for (const auto& dependency : moduleRules.publicDependencies)
            ResolveDependencies(dependency, dependencies);

            
        if (!bIncludeThisPrivateDependencies)
            return;

        for (const auto& dependency : moduleRules.privateDependencies)
            ResolveDependencies(dependency, dependencies);
    }
}