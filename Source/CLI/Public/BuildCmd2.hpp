#pragma once

#include "CLI/CLI11.hpp"
#include <filesystem>
#include <string>
#include <tuple>
#include <vector>
#include <functional>

struct CmdUnitOptions
{
    std::filesystem::path rootPath;
    std::string unitName;
    std::string unitType;
    std::string targetName;
};

enum class CompilationFlags : uint32_t
{
    None = 0x00, // No compilation flags set (dry run)
    CompileUnit = 0x01,
    CompileTests = 0x02
};

inline CompilationFlags operator|(CompilationFlags lhs, CompilationFlags rhs)
{
    return static_cast<CompilationFlags>(
        static_cast<uint32_t>(lhs) | static_cast<uint32_t>(rhs)
    );
}

inline CompilationFlags operator&(CompilationFlags lhs, CompilationFlags rhs)
{
    return static_cast<CompilationFlags>(
        static_cast<uint32_t>(lhs) & static_cast<uint32_t>(rhs)
    );
}

struct BuildOptions
{
    CompilationFlags compilationFlags{ static_cast<CompilationFlags>(0) };
    bool bForceRebuild{ false };
    bool bDisplayCompileCommands{ false };
};

class BuildCmd2
{
public:
    BuildCmd2(CLI::App* app);

    std::filesystem::path GetBuildConfigFilePath() const;

    CmdUnitOptions GetMainUnitOptions() const;
    std::vector<CmdUnitOptions> GetDependencyOptions() const;

    std::string GetTargetSystem() const;
    std::string GetTargetCpuArchitecture() const;
    std::string GetTargetCpu() const;
    std::string GetTargetAbi() const;

    BuildOptions GetBuildOptions() const;

    /**
     * @brief Registers a callback function to be invoked when the build command is executed.
     * 
     * @info Only one callback can be registered, and it will be invoked when the build command is executed.
     * 
     * @param callback The callback function to be invoked when the build command is executed.
     * @return BuildCmd2& A reference to the current BuildCmd2 instance.
     */
    BuildCmd2& NotifyOnBuild(std::function<void(const BuildCmd2&)> callback);

private:
    std::vector<std::tuple<std::filesystem::path, std::string, std::string, std::string>> dependencies;
    CmdUnitOptions mainUnit;

    std::string osTarget;
    std::string cpuArchitectureTarget;
    std::string envTarget;
    std::string cpuTarget;

    bool bCompileUnitTests{ false };
    bool bCompileOnlyTests{ false };
    bool bDryRun{ false };

    bool bForceRebuild{ false };
    bool bDisplayCompileCommands{ false };

    std::filesystem::path configFile;
    std::function<void(const BuildCmd2&)> callback;
};