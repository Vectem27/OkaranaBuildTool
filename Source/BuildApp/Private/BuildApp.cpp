#include "BuildApp.hpp"

#include "BuildScheduler.hpp"
#include "ConfigTable.hpp"
#include "LuaConfigReaderFactory.hpp"
#include "NativeModuleBuildPlanner.hpp"
#include "NativeArtifact.hpp"
#include "NativeUnitBuildPlanner.hpp"
#include "ProjectBuildConfigManager.hpp"
#include "ProjectModuleManager.hpp"
#include "ProjectUnitsManager.hpp"
#include <memory>
#include <string>
#include <print>
#include <unordered_map>
#include <unordered_set>

namespace fs = std::filesystem;

BuildApp::BuildApp(const BuildRequestData& buildRequest)
    : buildRequest(buildRequest)
{
    // Initialization
    auto luaConfigReaderFactory = GenerateConfigReaderFactory();
    if (!luaConfigReaderFactory)
        throw std::runtime_error("LuaConfigReaderFactory is not initialized.");

    buildConfigManager = std::make_unique<OBT::ProjectBuildConfigManager>(*luaConfigReaderFactory, buildRequest.configFile);
    if (!buildConfigManager)
        throw std::runtime_error("ProjectBuildConfigManager is not initialized.");

    std::optional<OBT::TargetConfig> targetConfig = buildConfigManager->GetUnitConfig(buildRequest.mainUnitData.unitType).targetConfig;
    if (!targetConfig.has_value())
        throw std::runtime_error("Target config doesn't exist for : " + buildRequest.mainUnitData.unitType);

   mainTargetFile = targetConfig.value().GetRealTargetRulesFilePath(buildRequest.mainUnitData.targetName);

   // Unit manager initialization
   OBT::ManagerUnitInfo mainUnitInfo{
        .unitName = buildRequest.mainUnitData.unitName,
        .unitType = buildRequest.mainUnitData.unitType,
        .targetFilePath = buildRequest.mainUnitData.rootPath / mainTargetFile,
        .targetName = buildRequest.mainUnitData.targetName,
        .unitRootPath = buildRequest.mainUnitData.rootPath,
        .systemTarget = buildRequest.targetEnvironment.system, // TODO: Define target triple dynamically + by the command
        .cpuArchitectureTarget = buildRequest.targetEnvironment.cpuArchitecture,
        .environmentTarget = buildRequest.targetEnvironment.abi, 
        .cpuTarget = buildRequest.targetEnvironment.cpu,
        .toolchain = "" // TODO: Change the toolchain management to be language-specific
    };

    this->unitManager = std::make_unique<OBT::ProjectUnitsManager>(
        buildRequest.configFile, 
        *buildConfigManager, 
        *luaConfigReaderFactory, 
        mainUnitInfo
    );

    for(const auto& depData : buildRequest.dependencyData)
    {
        OBT::TargetConfig targetConfig = buildConfigManager->GetUnitConfig(depData.unitType).targetConfig.value();
        fs::path targetFile = targetConfig.GetRealTargetRulesFilePath(depData.targetName);

        OBT::ManagerUnitInfo depUnitInfo{
            .unitName = depData.unitName,
            .unitType = depData.unitType,
            .targetFilePath = targetFile,
            .targetName = depData.targetName,
            .unitRootPath = depData.rootPath,
            .systemTarget = buildRequest.targetEnvironment.system,
            .cpuArchitectureTarget = buildRequest.targetEnvironment.cpuArchitecture,
            .environmentTarget = buildRequest.targetEnvironment.abi, 
            .cpuTarget = buildRequest.targetEnvironment.cpu,
            .toolchain = "" // Useful for the toolchain compatibility check
        };
        unitManager->AddDependencyUnit(depUnitInfo);
    }

    if(!unitManager->Process()) // Process initialization
        throw std::runtime_error("Unknown unit manager processing error : Processing failed");
}

BuildApp::~BuildApp() = default;

void BuildApp::BuildUnit(std::string_view unitName, const AppBuildOptions& options, bool bBuildSubUnits)
{
    // Configuration for building the unit

    auto luaConfigReaderFactory = GenerateConfigReaderFactory();
    if (!luaConfigReaderFactory)
        throw std::runtime_error("LuaConfigReaderFactory is not initialized.");

    constexpr bool bIncludeTests = false;

    OBT::ProjectModuleManager moduleManager(
        buildRequest.mainUnitData.unitName, 
        *luaConfigReaderFactory, 
        *buildConfigManager, 
        *unitManager, 
        std::vector<fs::path>({buildRequest.configFile}), 
        bIncludeTests
    );
    
    for (const auto& depData : buildRequest.dependencyData)
        moduleManager.AddUnitModules(depData.unitName);

    // TODO: Build the sub-units recursively if bBuildSubUnits is true

    // Building the unit
    /*std::println("Building unit: {}", unitName);

    std::unordered_map<std::string, OBT::ModuleBuildPlan> moduleBuildPlans;
    OBT::BuildTaskManager unitBuildTaskManager;

    fs::path moduleOutputDir = "./Build/Modules"; // TODO: Set the real dynamic output directory for artifacts
    
    for (const auto& moduleName : moduleManager.GetModuleNames())
    {
        std::shared_ptr<OBT::BuildTaskManager> modBuildTaskManager = std::make_shared<OBT::BuildTaskManager>();
        OBT::NativeModuleBuildPlanner modBuildPlanner(
            moduleOutputDir, moduleManager
        ); 

        OBT::ModuleBuildPlan plan = modBuildPlanner.PlanModuleBuild(moduleName, modBuildTaskManager.get());
        moduleBuildPlans[moduleName] = plan;

        auto execFunc = [moduleName, modBuildTaskManager, plan](
            bool areInputArtifactsDirty, 
            std::unordered_set<std::string>& outDirtyOutputArtifacts
        // TODO: Add a  method to only get the plan output without every compilation request
        ) -> bool 
        {
            std::println("Dry-run: Build module '{}'", moduleName);

            try
            {
                OBT::BuildScheduler modBuildScheduler(*modBuildTaskManager);
                modBuildScheduler.ScheduleBuild();
                modBuildScheduler.ExecuteBuild();
            }
            catch (const std::exception& e)
            {
                std::println("Error building module '{}': {}", moduleName, e.what());
                return false;
            }

            std::println("Dry-run: Archiving module '{}'", moduleName);

            // Insert all produced artifacts into the set of dirty output artifacts
            // TODO: Check if the produced artifacts are actually dirty before marking them as such
            for (const auto& artifact : plan.producedArtifacts)
                outDirtyOutputArtifacts.insert(artifact.name);
        
            return true;
        };
        
        unitBuildTaskManager.RegisterBuildTask(
            OBT::BuildTaskRegistryInfo{
                .inputArtifacts = plan.requiredArtifacts,
                .outputArtifacts = plan.producedArtifacts,
                .execute = execFunc
            }
        );
    }*/

    /*std::unordered_set<OBT::NativeArtifact> linkInputArtifacts;
    std::unordered_set<OBT::NativeArtifact> linkOutputArtifacts {
        OBT::NativeArtifact{
            .name = buildRequest.mainUnitData.unitName,
            .path = fs::path("./Build") / buildRequest.mainUnitData.unitName,
            .type = OBT::NativeArtifactType::Executable
        }
    };

    for (const auto& [moduleName, plan] : moduleBuildPlans)
    {
        for (const auto& artifact : plan.producedArtifacts)
        {
            if (artifact.type == OBT::NativeArtifactType::StaticLibrary || 
                artifact.type == OBT::NativeArtifactType::SharedLibrary ||
                artifact.type == OBT::NativeArtifactType::Object)
                linkInputArtifacts.insert(artifact);
        }
    }

    auto execLinkFunc = [buildRequest = buildRequest, moduleBuildPlans](
        bool areInputArtifactsDirty, 
        std::unordered_set<std::string>& outDirtyOutputArtifacts
    ) -> bool 
    {
        std::println("Dry-run: linking unit '{}'", buildRequest.mainUnitData.unitName);

        // Insert all produced artifacts into the set of dirty output artifacts
        // TODO: Check if the produced artifacts are actually dirty before marking them as such
        outDirtyOutputArtifacts.insert(buildRequest.mainUnitData.unitName);
    
        return true;
    };

    unitBuildTaskManager.RegisterBuildTask(
        OBT::BuildTaskRegistryInfo{
            .inputArtifacts = linkInputArtifacts,
            .outputArtifacts = linkOutputArtifacts,
            .execute = execLinkFunc
        }
    );

    std::println("Dry-run: Build unit '{}'", buildRequest.mainUnitData.unitName);

    try
    {
        OBT::BuildScheduler unitBuildScheduler(unitBuildTaskManager);
        unitBuildScheduler.ScheduleBuild();
        unitBuildScheduler.ExecuteBuild();
    }
    catch (const std::exception& e)
    {
        std::println("Error building unit '{}': {}", buildRequest.mainUnitData.unitName, e.what());
    }

    std::println("Warning: Real build not implemented yet"); */


    OBT::BuildTaskManager unitBuildTaskManager;

    OBT::NativeUnitBuildPlanner buildPlanner("./Build", *unitManager, moduleManager, unitBuildTaskManager);


    std::unordered_set<std::string> unitModules;
    for (const auto& [modName, _] : unitManager->GetMainUnitRules().modules)
        unitModules.insert(modName);

    buildPlanner.PlanUnitBuild(unitName, unitModules);

    std::println("Dry-run: Build unit '{}'", unitName);

    try
    {
        OBT::BuildScheduler unitBuildScheduler(unitBuildTaskManager);
        unitBuildScheduler.ScheduleBuild();
        unitBuildScheduler.ExecuteBuild();
    }
    catch (const std::exception& e)
    {
        std::println("Error building unit '{}': {}", unitName, e.what());
    }
}

std::shared_ptr<OBT::LuaConfigReaderFactory> BuildApp::GenerateConfigReaderFactory()
{
    auto luaConfigReaderFactory = std::make_shared<OBT::LuaConfigReaderFactory>();

    luaConfigReaderFactory->AddFieldsToAddByDefault("OBT_VERSION", OBT::ConfigField((uint8_t)OBT_MAJOR_VERSION << 16 | (uint8_t)OBT_MINOR_VERSION << 8 | (uint8_t)OBT_PATCH_VERSION));
    luaConfigReaderFactory->AddFieldsToAddByDefault("OBT_VERSION_PRETTY", OBT::ConfigField(std::to_string(OBT_MAJOR_VERSION) + "." + std::to_string(OBT_MINOR_VERSION) + "." + std::to_string(OBT_PATCH_VERSION)));
    luaConfigReaderFactory->AddFieldsToAddByDefault("OBT_MAJOR_VERSION", OBT::ConfigField((uint8_t)OBT_MAJOR_VERSION));
    luaConfigReaderFactory->AddFieldsToAddByDefault("OBT_MINOR_VERSION", OBT::ConfigField((uint8_t)OBT_MINOR_VERSION));
    luaConfigReaderFactory->AddFieldsToAddByDefault("OBT_PATCH_VERSION", OBT::ConfigField((uint8_t)OBT_PATCH_VERSION));

    OBT::ConfigTable hostEnvTable;
    hostEnvTable.Add("System", OBT::ConfigField(buildRequest.hostEnvironment.system));
    hostEnvTable.Add("Architecture", OBT::ConfigField(buildRequest.hostEnvironment.cpuArchitecture));
    hostEnvTable.Add("Environment", OBT::ConfigField(buildRequest.hostEnvironment.abi));
    hostEnvTable.Add("Cpu", OBT::ConfigField(buildRequest.hostEnvironment.cpu));

    OBT::ConfigTable targetEnvTable;
    targetEnvTable.Add("System", OBT::ConfigField(buildRequest.targetEnvironment.system));
    targetEnvTable.Add("Architecture", OBT::ConfigField(buildRequest.targetEnvironment.cpuArchitecture));
    targetEnvTable.Add("Environment", OBT::ConfigField(buildRequest.targetEnvironment.abi));
    targetEnvTable.Add("Cpu", OBT::ConfigField(buildRequest.targetEnvironment.cpu));

    luaConfigReaderFactory->AddFieldsToAddByDefault("HostEnvironment", OBT::ConfigField(hostEnvTable));
    luaConfigReaderFactory->AddFieldsToAddByDefault("TargetEnvironment", OBT::ConfigField(targetEnvTable));

    return luaConfigReaderFactory;
}
