#pragma once


#include <functional>
#include <string>
#include <filesystem>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace OBT
{
    class IBuildConfigManager;
    class IUnitManager;
    class IModuleManager;

    enum class NativeArtifactType
    {
        Object,
        StaticLibrary,
        SharedLibrary,
        Executable,
        BitcodeModule,
        PrecompiledHeader
    };

    struct NativeArtifact
    {
        std::filesystem::path path;
        NativeArtifactType type;
    };

    struct NativeCompilationSearchPaths
    {
        /** Directories containing header files */
        std::vector<std::filesystem::path> includeDirectories;
        /** Directories containing module files (e.g., for C++ modules)*/
        std::vector<std::filesystem::path> moduleDirectories;
        /** Directories containing source files (e.g., for rust, ) */
        std::vector<std::filesystem::path> sourceDirectories;
    };

    struct NativeFileCompilationRequest
    {
        std::filesystem::path sourceFile;
        std::vector<NativeArtifact> outputArtifacts;

        std::string language;
    };
    
    struct NativeCompilationDefinitions
    {
        std::unordered_map<std::string, std::string> common;
        //std::unordered_map<Language, std::unordered_map<std::string, std::string>> languageBasedDefinitions;
    };

    struct ModuleCompilationPlan
    {
        std::string moduleName;

        std::vector<NativeFileCompilationRequest> fileCompilationRequests;
        NativeCompilationSearchPaths searchPaths;
        NativeCompilationDefinitions compilationDefinitions;
    };

    class NativeCompilationPlanner
    {
    public:
        NativeCompilationPlanner(const std::filesystem::path& artifactsOutputDirectory, IModuleManager& moduleManager) 
            : artifactsOutputDirectory(artifactsOutputDirectory), moduleManager(moduleManager) 
        {}

        /**
         * @brief Adds a handler for source files with specific extensions, specifying the language and the types of artifacts to generate.
         * 
         * @throws PlannerException if a handler for any of the specified file extensions already exists.
         *
         * @param fileExtensions The set of file extensions this handler should manage.
         * @param language The programming language of the source files.
         * @param artifactExtensionsAndTypes A vector of pairs, each containing an artifact file extension and its corresponding type.
         */
        void AddSourceFileHandler(
            const std::unordered_set<std::string>& fileExtensions, 
            const std::string& language, 
            std::vector<std::pair<std::string, NativeArtifactType>> artifactExtensionsAndTypes
        );

        ModuleCompilationPlan PlanModuleCompilation(const std::string& moduleName);

    protected:
        std::filesystem::path GetArtifactsOutputDirectory() const { return artifactsOutputDirectory; }

        std::vector<NativeFileCompilationRequest> GatherSourceFilesForModule(const std::string& moduleName);

    private:
        std::filesystem::path artifactsOutputDirectory;

        IModuleManager& moduleManager;

        using RequestGenerator = std::function<NativeFileCompilationRequest(const std::filesystem::path &)>;
        std::unordered_map<std::string, RequestGenerator> fileCompilRequestGeneratorByFileExtension;
    };
}