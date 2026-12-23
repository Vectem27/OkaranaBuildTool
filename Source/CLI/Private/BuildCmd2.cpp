#include "BuildCmd2.hpp"

#include "HostEnvironnment.hpp"

BuildCmd2::BuildCmd2(CLI::App* app)
{
    auto* build = app->add_subcommand("build2", "Build the project");

    // Main unit options
    build->add_option("root", mainUnit.rootPath, "Project root path")->required();
    build->add_option("unit-name", mainUnit.unitName, "Unit name")->required();
    build->add_option("unit-type", mainUnit.unitType, "Unit type")->required();
    build->add_option("target", mainUnit.targetName, "Target name")->required();


    // Dependency options
    build->add_option(
        "-d,--dependency", dependencies, "root-path unit-name unit-type target-name (repeatable)"
    )->check(CLI::ExistingDirectory.application_index(0))->option_text("[DIR, DIR, TEXT, TEXT]");


    // Build config file option
    build->add_option("-c,--config", configFile, "Config file path")->check(CLI::ExistingFile);


    // Target options
    build->add_option(
        "-s,--system", osTarget, "Target system (Windows, Linux, MacOS, ...)"
    )->default_val(HostEnvironment::GetSystem());

    build->add_option(
        "-e,--env", envTarget, "Target environment (GNU, MSVC, MUSL, Apple, ...)"
    )->default_val(HostEnvironment::GetAbi());

    build->add_option(
        "-a,--cpu-architecture", cpuArchitectureTarget, "Target CPU architecture (X86_64, ARM64, X86, ARM, ...)"
    )->default_val(HostEnvironment::GetCpuArchitecture());

    build->add_option("--cpu", cpuTarget, "Target CPU");


    // Build options
    build->add_flag("--only-tests", bCompileOnlyTests, "Compile only unit tests")->default_val(false);
    build->add_flag("--build-tests", bCompileUnitTests, "Compile unit tests")->default_val(false);
    build->add_flag("--dry-run", bDryRun, "Perform a dry run without actual compilation")->default_val(false);
    build->add_flag("--force-rebuild", bForceRebuild, "Force rebuild")->default_val(false);
    build->add_flag("--display-compile-commands", bDisplayCompileCommands, "Display compile commands")->default_val(false);

    // Validate dependency directories before invoking the callback
    build->callback([this] {
        for (const auto& [root, unitName, unitType, targetName] : this->dependencies)
        {
            auto unit_path = root;
            if (!std::filesystem::is_directory(unit_path))
            {
                throw CLI::ValidationError(
                    "--dependency",
                    "The directory '" + unit_path.string() + "' does not exist"
                );
            }
        }

        if (callback)
            callback(*this);
    });
}

CmdUnitOptions BuildCmd2::GetMainUnitOptions() const
{
    return mainUnit;
}

std::vector<CmdUnitOptions> BuildCmd2::GetDependencyOptions() const
{
    std::vector<CmdUnitOptions> result;
    result.reserve(dependencies.size());

    for (const auto& [root, unitName, unitType, targetName] : dependencies)
        result.push_back({root, unitName, unitType, targetName});
    return result;
}

std::filesystem::path BuildCmd2::GetBuildConfigFilePath() const
{
    return configFile;
}

std::string BuildCmd2::GetTargetSystem() const
{
    return osTarget;
}

std::string BuildCmd2::GetTargetCpuArchitecture() const
{
    return cpuArchitectureTarget;
}

std::string BuildCmd2::GetTargetAbi() const
{
    return envTarget;
}

std::string BuildCmd2::GetTargetCpu() const
{
    return cpuTarget;
}

BuildOptions BuildCmd2::GetBuildOptions() const
{
    BuildOptions options {
        .compilationFlags =CompilationFlags::None
    };

    const bool bShouldCompileUnit = !bDryRun && !bCompileOnlyTests;
    const bool bShouldCompileTests = !bDryRun && (bCompileOnlyTests || bCompileUnitTests);

    if (bShouldCompileUnit)
        options.compilationFlags = options.compilationFlags | CompilationFlags::CompileUnit;

    if (bShouldCompileTests)
        options.compilationFlags = options.compilationFlags | CompilationFlags::CompileTests;
    
    return options;
}

BuildCmd2& BuildCmd2::NotifyOnBuild(std::function<void(const BuildCmd2&)> callback)
{
    this->callback = callback;
    return *this;
}

