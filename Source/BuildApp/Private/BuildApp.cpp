#include "BuildApp.hpp"

#include "ConfigTable.hpp"
#include "LuaConfigReaderFactory.hpp"
#include "ProjectBuildConfigManager.hpp"
#include "ProjectModuleManager.hpp"
#include "ProjectUnitsManager.hpp"
#include "NativeCompilationPlanner.hpp"
#include <memory>
#include <string>
#include <print>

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
    std::println("Building unit: {}", unitName);

    OBT::NativeCompilationPlanner compilationPlanner("./Build/Artifacts", moduleManager); // TODO: Set the real output directory for artifacts

    compilationPlanner.AddSourceFileHandler(
        {".c"},
        "C",
        { {".o", OBT::NativeArtifactType::Object} }
    );

    compilationPlanner.AddSourceFileHandler(
        {".cpp", ".cxx", ".cc"},
        "CXX",
        { {".o", OBT::NativeArtifactType::Object} }
    );

    // Check if the feature (c++ modules) is enabled and enabled for the current build before adding the handler
    compilationPlanner.AddSourceFileHandler(
        {".cppm", ".ixx"},
        "CXX",
        { 
            {".o", OBT::NativeArtifactType::Object}, 
            {".pcm", OBT::NativeArtifactType::BitcodeModule} // TODO: Change the name with the compiler specific output file extension
        }
    );

    compilationPlanner.AddSourceFileHandler(
        {".rs"},
        "Rust",
        { {".o", OBT::NativeArtifactType::Object} }
    );

    for (const auto& module : moduleManager.GetModuleNames())
    {
        auto plan = compilationPlanner.PlanModuleCompilation(module);
        std::println("Planned compilation for module: {}", module);
    }

    std::println("Build not implemented yet");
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
