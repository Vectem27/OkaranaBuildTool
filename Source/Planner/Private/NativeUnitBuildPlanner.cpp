#include "NativeUnitBuildPlanner.hpp"

#include "BuildScheduler.hpp"
#include "NativeModuleBuildPlanner.hpp"

#include <print>

namespace fs = std::filesystem;

namespace OBT
{
    NativeUnitBuildPlanner::NativeUnitBuildPlanner(
            const std::filesystem::path& buildOutputDirectory, 
            IUnitManager& unitManager,
            IModuleManager& moduleManager,
            BuildTaskManager& buildTaskManager
        )
        : buildOutputDirectory(buildOutputDirectory),
          unitManager(unitManager),
          moduleManager(moduleManager),
          buildTaskManager(buildTaskManager)
    {
    }

    NativeUnitBuildPlan NativeUnitBuildPlanner::PlanUnitBuild(std::string_view unitName, std::unordered_set<std::string> includedModules) const
    {
        std::println("Building unit: {}", unitName);
        auto unitRules = unitManager.GetUnitRules(unitName.data());

        // Fast fail checks
        for (const auto& module : includedModules)
        {
            if (!unitRules.modules.contains(module))
                throw std::runtime_error("Module " + module + " is not part of unit " + std::string(unitName));
        }


        // Plan the build for the included modules
        NativeUnitBuildPlan plan;
        plan.unitName = std::string(unitName);

        // Plan this module build for each included module

        std::unordered_map<std::string, OBT::ModuleBuildPlan> moduleBuildPlans;

        fs::path moduleOutputDir = "./Build/Modules"; // TODO: Set the real dynamic output directory for artifacts
        
        for (const auto& moduleName : includedModules)
        {
            std::shared_ptr<BuildTaskManager> modBuildTaskManager = std::make_shared<OBT::BuildTaskManager>();
            NativeModuleBuildPlanner modBuildPlanner(
                moduleOutputDir, moduleManager
            ); 

            ModuleBuildPlan plan = modBuildPlanner.PlanModuleBuild(moduleName, modBuildTaskManager.get());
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
                    BuildScheduler modBuildScheduler(*modBuildTaskManager);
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
            
            buildTaskManager.RegisterBuildTask(
                BuildTaskRegistryInfo{
                    .inputArtifacts = plan.requiredArtifacts,
                    .outputArtifacts = plan.producedArtifacts,
                    .execute = execFunc
                }
            );
        }

        // TODO: Fake plan other unit dependency modules to link them properly with this unit

        // Link unit

        std::unordered_set<OBT::NativeArtifact> linkInputArtifacts;
        std::unordered_set<OBT::NativeArtifact> linkOutputArtifacts {
            OBT::NativeArtifact{
                .name = unitName.data(),
                .path = fs::path("./Build") / unitName,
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

        auto execLinkFunc = [unitName, moduleBuildPlans](
            bool areInputArtifactsDirty, 
            std::unordered_set<std::string>& outDirtyOutputArtifacts
        ) -> bool 
        {
            std::println("Dry-run: linking unit '{}'", unitName);

            // Insert all produced artifacts into the set of dirty output artifacts
            // TODO: Check if the produced artifacts are actually dirty before marking them as such
            outDirtyOutputArtifacts.insert(unitName.data());
        
            return true;
        };

        buildTaskManager.RegisterBuildTask(
            OBT::BuildTaskRegistryInfo{
                .inputArtifacts = linkInputArtifacts,
                .outputArtifacts = linkOutputArtifacts,
                .execute = execLinkFunc
            }
        );

        std::println("Warning: Real build not implemented yet");

        return plan;
    }
}