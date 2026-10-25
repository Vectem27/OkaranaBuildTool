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
}

class AppUnitCompiler
{
public:
    AppUnitCompiler( 
        const OBT::IBuildConfigManager& configManager,
        const OBT::IModuleCompiler& modCompiler, const OBT::IModuleManager& modManager,
        const OBT::IUnitManager& unitManager,
        const OBT::IUnitLinker& linker);

    void CompileUnit(const std::string& unitName);

    // std::filesystem::path GetUnitBuildOutput(
    //     const OBT::IBuildConfigManager& configManager, const OBT::IUnitManager& unitManager, 
    //     const std::string& unitName, const std::string& targetName, const std::string& osTarget);

protected:

    void AddModuleInclude(std::unordered_set<std::string>& addedModules, std::unordered_set<std::filesystem::path>& includes, const OBT::IModuleManager& moduleManager, const std::string& modName, bool bRecursive, bool addPrivate = false);
    void AddUnitLinkDeps(std::unordered_set<std::string>& addedUnits, OBT::ProjectDependencyScheduler& scheduler, const OBT::IBuildConfigManager& configManager, const OBT::IUnitManager& unitManager, const std::string& unitName, bool bIgnoreFirst = false);
    void AddUnitModuleDeps(std::unordered_set<std::string>& addedUnits, OBT::ProjectDependencyScheduler& scheduler, 
        std::vector<std::filesystem::path>& additionalLibraryDirs, std::vector<std::string>& additionalSharedLibs, 
        const OBT::IBuildConfigManager& configManager, const OBT::IModuleManager& modManager, 
        const OBT::IUnitManager& unitManager, const std::string& unitName, bool bIsFirst = false, bool bSharedUnit = false);
    void CompileModule(
        const OBT::IModuleCompiler& moduleCompiler,
        const OBT::IModuleManager& moduleManager, OBT::TargetInfo target,
        const std::filesystem::path& buildOutputDir, const std::string& modName, bool bCompileForSharedUnit);

private:
    const OBT::IBuildConfigManager& configManager;
    const OBT::IModuleCompiler& modCompiler;
    const OBT::IModuleManager& modManager;
    const OBT::IUnitLinker& linker;
    const OBT::IUnitManager& unitManager;

    const std::filesystem::path MOD_REL_OUT_PATH = "ModuleLibs";
};

