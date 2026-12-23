#include "NativeCompilationPlanner.hpp"

#include "FileHelper.hpp"
#include "ModuleDependencyHelper.hpp"
#include "IModuleManager.hpp"
#include "PlannerException.hpp"
#include <algorithm>

namespace fs = std::filesystem;

namespace OBT
{
    ModuleCompilationPlan NativeCompilationPlanner::PlanModuleCompilation(const std::string& moduleName)
    {
        ModuleCompilationPlan plan;
        plan.moduleName = moduleName;


        // Adding source files from the module itself

        plan.fileCompilationRequests = GatherSourceFilesForModule(moduleName);

        // Adding dependencies' information to the compilation plan

        std::unordered_set<std::string> dependencies;
        auto moduleDependencyHelper = ModuleDependencyHelper(moduleManager);
        moduleDependencyHelper.ResolveDependencies(moduleName, dependencies);

        for (const auto& dependency : dependencies)
        {
            auto depRules = moduleManager.GetModuleRules(dependency);

            for (const auto& incDir : depRules.publicIncludePaths)
                plan.searchPaths.includeDirectories.push_back(depRules.rootDir / incDir);
            for (const auto& [defName, defValue] : depRules.publicDefinitions)
                plan.compilationDefinitions.common.emplace(defName, defValue);

            if (dependency == moduleName)
            {
                for (const auto& incDir : depRules.privateIncludePaths)
                    plan.searchPaths.includeDirectories.push_back(depRules.rootDir / incDir);
                for (const auto& [defName, defValue] : depRules.privateDefinitions)
                    plan.compilationDefinitions.common.emplace(defName, defValue);
            }
        }

        // TODO: Add precompiled headers and other special artifacts if needed

        return plan;
    }

    void NativeCompilationPlanner::AddSourceFileHandler(
        const std::unordered_set<std::string>& fileExtensions, 
        const std::string& language, 
        std::vector<std::pair<std::string, NativeArtifactType>> artifactExtensionsAndTypes
    )
    {
        for (const auto& ext : fileExtensions)
        {
            if (fileCompilRequestGeneratorByFileExtension.contains(ext))
                throw PlannerException("Handler for file extension already exists: " + ext);

            fileCompilRequestGeneratorByFileExtension[ext] = [this, language, artifactExtensionsAndTypes](const std::filesystem::path& sourceFile) {
                NativeFileCompilationRequest request;
                request.sourceFile = sourceFile;
                request.language = language;

                for (const auto& [artifactExt, artifactType] : artifactExtensionsAndTypes)
                {
                    NativeArtifact artifact;
                    artifact.path = GetArtifactsOutputDirectory() / (sourceFile.stem().string() + artifactExt);
                    artifact.type = artifactType;
                    request.outputArtifacts.push_back(artifact);
                }

                return request;
            };
        }
    }

    std::vector<NativeFileCompilationRequest> NativeCompilationPlanner::GatherSourceFilesForModule(
        const std::string& moduleName
    )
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