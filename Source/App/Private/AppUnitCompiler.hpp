#pragma once

#include "CompilationTypes.hpp"
#include "IBuildConfigManager.hpp"
#include "ProjectModuleDependencyHelper.hpp"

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
    void CompileUnitTest(const std::string& unitName, const std::string& testModuleName);

protected:
    void AddUnitStaticLibDeps(std::unordered_set<std::string>& addedUnits, OBT::ProjectDependencyScheduler& scheduler, 
        std::vector<std::filesystem::path>& additionalLibraryDirs, 
        const std::string& unitName, bool bIsFirst = false, bool bSharedUnit = false);
    void CompileModule(OBT::TargetInfo target,
        const std::filesystem::path& buildOutputDir, const std::string& modName, bool bCompileForSharedUnit);

    OBT::UnitLinkInfo CreateLinkInfo(const std::string& unitName, OBT::LinkType linkType, 
        std::filesystem::path buildOutput,
        OBT::ProjectModuleDependencyHelper::ModuleRecursiveInformations modInfos, bool bRemoveUnusedModules = false);
    void CopyRuntimeDependencies(const std::string& unitName, const std::filesystem::path& buildOutput,
        const OBT::ProjectModuleDependencyHelper::ModuleRecursiveInformations& modInfos);

private:
    const OBT::IBuildConfigManager& configManager;
    const OBT::IModuleCompiler& modCompiler;
    const OBT::IModuleManager& modManager;
    const OBT::IUnitLinker& linker;
    const OBT::IUnitManager& unitManager;

    OBT::ProjectModuleDependencyHelper& moduleDependencyHelper;

    const std::filesystem::path MOD_REL_OUT_PATH = "ModuleLibs";
};

