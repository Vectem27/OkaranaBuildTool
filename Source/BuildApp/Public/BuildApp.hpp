#pragma once

#include <filesystem>
#include <vector>

namespace OBT 
{
    class LuaConfigReaderFactory;
    class ProjectBuildConfigManager;
    class ProjectUnitsManager;
}

struct ProjectData
{
    std::filesystem::path rootPath;
    std::string unitName;
    std::string unitType;
    std::string targetName;
};

struct BuildEnvironment
{
    std::string system;
    std::string cpuArchitecture;
    std::string abi;
    std::string cpu;
};

struct BuildRequestData
{
    std::filesystem::path configFile;

    ProjectData mainUnitData;

    BuildEnvironment hostEnvironment;
    BuildEnvironment targetEnvironment;

    std::vector<ProjectData> dependencyData;

    // TODO: Add requested toolchain for languages or the link
};

struct AppBuildOptions
{
    bool dryRun = false;
    bool forceRebuild = false;
    bool displayCompileCommands = false;
};

class BuildApp
{
public:
    BuildApp(const BuildRequestData& buildRequest);
    ~BuildApp();

    /**
     * @brief Builds the specified unit with the given build options.
     * 
     * @info This function can only build the main unit or its sub-units.
     * 
     * @param unitName The name of the unit to build.
     * @param options The build options to use for building the unit.
     * @param bBuildSubUnits Whether to build the sub-units of the specified unit.
     */
    void BuildUnit(std::string_view unitName, const AppBuildOptions& options, bool bBuildSubUnits = true);

    // void BuildTest(std::string_view subUnitName, std::string_view testName);
    
protected:
    std::shared_ptr<OBT::LuaConfigReaderFactory> GenerateConfigReaderFactory();

private:
    BuildRequestData buildRequest;
    std::unique_ptr<OBT::ProjectBuildConfigManager> buildConfigManager;
    std::unique_ptr<OBT::ProjectUnitsManager> unitManager;
    std::filesystem::path mainTargetFile;
};