#pragma once

#include <string_view>
#include <unordered_set>
namespace OBT
{
    class IModuleManager;

    class ModuleDependencyHelper
    {
    public:
        ModuleDependencyHelper(IModuleManager& moduleManager) : moduleManager(moduleManager) {}

        void ResolveDependencies(std::string_view moduleName, std::unordered_set<std::string>& dependencies, bool bIncludeThisPrivateDependencies = true);

    private:
        IModuleManager& moduleManager;
    };
}