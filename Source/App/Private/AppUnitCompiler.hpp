#pragma once

#include <string>
#include <filesystem>
#include <unordered_set>
#include <vector>
namespace OBT
{
    class IModuleCompiler;
    class IModuleManager;
    class IUnitLinker;
    class IUnitManager;
    class IBuildConfigManager;
    class ProjectDependencyScheduler;
    class CompileCommandManager;
    class TargetInfo;
    class ProjectModuleDependencyHelper;
}

class AppUnitCompiler
{
public:
    AppUnitCompiler( 
        const OBT::IBuildConfigManager& configManager,
        const OBT::IModuleCompiler& modCompiler, const OBT::IModuleManager& modManager,
        const OBT::IUnitManager& unitManager,
        const OBT::IUnitLinker& linker,
        OBT::ProjectModuleDependencyHelper& moduleDependencyHelper);

    void CompileUnit(const std::string& unitName);

protected:
    void AddModuleInclude(std::unordered_set<std::string>& addedModules, std::unordered_set<std::filesystem::path>& includes, 
        const std::string& modName, bool bRecursive, bool addPrivate = false);
    void AddUnitLinkDeps(std::unordered_set<std::string>& addedUnits, OBT::ProjectDependencyScheduler& scheduler,
        const std::string& unitName, bool bIgnoreFirst = false);
    void AddUnitStaticLibDeps(std::unordered_set<std::string>& addedUnits, OBT::ProjectDependencyScheduler& scheduler, 
        std::vector<std::filesystem::path>& additionalLibraryDirs, 
        const std::string& unitName, bool bIsFirst = false, bool bSharedUnit = false);
    void CompileModule(OBT::TargetInfo target,
        const std::filesystem::path& buildOutputDir, const std::string& modName, bool bCompileForSharedUnit);

private:
    const OBT::IBuildConfigManager& configManager;
    const OBT::IModuleCompiler& modCompiler;
    const OBT::IModuleManager& modManager;
    const OBT::IUnitLinker& linker;
    const OBT::IUnitManager& unitManager;

    OBT::ProjectModuleDependencyHelper& moduleDependencyHelper;

    const std::filesystem::path MOD_REL_OUT_PATH = "ModuleLibs";
};

