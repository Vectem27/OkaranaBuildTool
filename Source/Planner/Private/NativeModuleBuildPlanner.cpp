#include "NativeModuleBuildPlanner.hpp"

#include "FileHelper.hpp"
#include "ModuleDependencyHelper.hpp"
#include "IModuleManager.hpp"
#include "NativeArtifact.hpp"
#include <algorithm>
#include <filesystem>
#include <print>
#include <unordered_set>

namespace fs = std::filesystem;

namespace OBT
{
    NativeModuleBuildPlanner::NativeModuleBuildPlanner(
        const std::filesystem::path& buildOutputDirectory, 
        IModuleManager& moduleManager
    ) 
        : buildOutputDirectory(buildOutputDirectory), 
            moduleManager(moduleManager)
    {
        fileCompilRequestGeneratorByFileExtension[".cpp"] = [](const std::filesystem::path& path) {
            NativeFileCompilationRequest request;
            request.sourceFile = path;
            request.language = "CXX";
            request.fileType = "CXX";

            return request;
        };
    }

    ModuleBuildPlan NativeModuleBuildPlanner::PlanModuleBuild(std::string_view moduleName, BuildTaskManager* buildTaskManager) const
    {
        const auto moduleBuildOutputDirectory = buildOutputDirectory / moduleName;
        const auto moduleMetaDataOutputDirectory = moduleBuildOutputDirectory / (moduleName.data() + std::string(".meta"));
        const auto moduleObjectOutputDirectory = moduleBuildOutputDirectory / "obj";

        const auto moduleRules = moduleManager.GetModuleRules(moduleName.data());

        ModuleBuildPlan plan;
        plan.moduleName = moduleName;

        // Adding dependencies' information to the compilation plan

        std::unordered_set<std::string> dependencies;
        auto moduleDependencyHelper = ModuleDependencyHelper(moduleManager);
        moduleDependencyHelper.ResolveDependencies(moduleName, dependencies);

        std::vector<fs::path> includeDirectories;
        std::unordered_map<std::string, std::string> definitions;

        for (const auto& dependency : dependencies)
        {
            auto depRules = moduleManager.GetModuleRules(dependency);

            for (const auto& incDir : depRules.publicIncludePaths)
                includeDirectories.push_back(depRules.rootDir / incDir);
            for (const auto& [defName, defValue] : depRules.publicDefinitions)
                definitions.emplace(defName, defValue);

            if (dependency == moduleName)
            {
                for (const auto& incDir : depRules.privateIncludePaths)
                    includeDirectories.push_back(depRules.rootDir / incDir);
                for (const auto& [defName, defValue] : depRules.privateDefinitions)
                    definitions.emplace(defName, defValue);
            }
        }

        // TODO: Add precompiled headers and other special artifacts if needed

        // Gathering module files for compilation

        auto modFiles = GatherModuleFiles(moduleName.data());
        for (const auto& file : modFiles)
        {
            if (file.language == "CXX")
            {
                if (file.fileType == "CXX")
                {
                    // Standard cpp source file
                    auto sourceArtifact = NativeArtifact{
                        .name = file.sourceFile.stem().string(),
                        .path = file.sourceFile,
                        .type = NativeArtifactType::SourceFile
                    };

                    auto objectArtifact = NativeArtifact{
                        .name = file.sourceFile.stem().string(),
                        .path = moduleObjectOutputDirectory / file.sourceFile.filename().replace_extension(".o"),
                        .type = NativeArtifactType::Object
                    };
                    // TODO: Add public module interface files as plan output artifacts if (public module interface exists)

                    // TODO: Add deps header files as artifacts when available (to check if they are dirty)

                    // Skip registering build tasks if no build task manager is provided.
                    if (!buildTaskManager)
                        continue;

                    std::unordered_set<NativeArtifact> inputArtifacts = {
                        sourceArtifact
                    }; 

                    std::unordered_set<NativeArtifact> outputArtifacts = {
                        objectArtifact
                    };

                    auto execFunc = [sourceArtifact, objectArtifact](
                        bool areInputArtifactsDirty, 
                        std::unordered_set<std::string>& outDirtyOutputArtifacts) -> bool 
                    {
                        std::println("Dry-run: compile '{}' to '{}'", fs::relative(sourceArtifact.path).string(), fs::relative(objectArtifact.path).string());
                        return true;
                    };

                    buildTaskManager->RegisterBuildTask(BuildTaskRegistryInfo{
                        .inputArtifacts = inputArtifacts,
                        .outputArtifacts = outputArtifacts,

                        .execute = execFunc
                    });
                }
            }
        }

        plan.requiredArtifacts = {}; 
        // TODO: Add input artifacts for the module (like c++ modules interface files or external pch)
        plan.producedArtifacts = {}; 
        plan.producedArtifacts.insert(NativeArtifact{
            .name = moduleName.data(),
            .path = moduleObjectOutputDirectory / (std::string("lib") + moduleName.data() + ".a"), // TODO: Set the correct path for the module lib based on the system. (e.g., For windows it might be ".lib")
            .type = NativeArtifactType::StaticLibrary
        });
        // TODO: Add module precompiled headers as produced artifacts (if any)
        // TODO: Add C++ module interface files as produced artifacts (if any)

        return plan;
    }

    std::vector<NativeFileCompilationRequest> NativeModuleBuildPlanner::GatherModuleFiles(
        const std::string& moduleName
    ) const
    {
        std::vector<NativeFileCompilationRequest> filePlan;

        auto modRules = moduleManager.GetModuleRules(moduleName);

        for (const auto& codeDir : modRules.codeDirectories)
        {
            fs::path codeRoot = modRules.rootDir / codeDir;
            if (!fs::is_directory(codeRoot))
                continue;

            for (const auto& entry : fs::recursive_directory_iterator(codeRoot))
            {
                if (entry.is_regular_file())
                {
                    auto path = entry.path();

                    bool bIgnore = std::any_of(
                        modRules.fileToIgnore.begin(),
                        modRules.fileToIgnore.end(),
                        [&path](const std::string& pattern) {
                            return OBT::DoesPathMatchPattern(path, pattern);
                        });

                    if (bIgnore)
                        continue;

                    auto extension = path.extension().string();
                    if (!fileCompilRequestGeneratorByFileExtension.contains(extension))
                        continue;

                    auto& FileCompilRequestGenerator = fileCompilRequestGeneratorByFileExtension.at(extension);
                    auto fileCompilRequest = FileCompilRequestGenerator(path);
                    filePlan.push_back(fileCompilRequest);
                }
            }
        }

        return filePlan;
    }
}