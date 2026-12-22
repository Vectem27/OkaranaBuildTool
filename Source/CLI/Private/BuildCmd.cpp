#include "BuildCmd.hpp"

BuildCmd::BuildCmd(CLI::App* app)
{
    auto* build = app->add_subcommand("build", "Build the project");

    build->add_option(
        "-d,--dependency", dependencies, "root-path unit-name unit-type target-name (repetable)"
    )->check(CLI::ExistingDirectory.application_index(0))->option_text("[DIR, DIR, TEXT, TEXT]");

    build->add_option("root", rootPath, "Project root path")->required();

    build->add_option("unit-name", relativeUnitName, "Unit name")
        ->required();

    build->add_option("unit-type", unitType, "Unit type")->required();

    build->add_option("target", target, "Target name")->required();

    build->add_option("-c,--config", configFile, "Config file path")
        ->check(CLI::ExistingFile);

    build->add_option("--cpu", cpuTarget, "Target CPU");
    build->add_option("-a,--cpu-architecture", cpuArchitectureTarget, "Target CPU architecture (X86_64, ARM, ...)");
    build->add_option("-e,--env", envTarget, "Target environment (gnu, msvc, ...)");
    build->add_option("-s,--system", osTarget, "Target system (Linux, Windows, ...)");
    build->add_option("-t,--toolchain", toolchain, "Toolchain to use");

    build->add_flag("--build-tests", bCompileUnitTests, "Compile unit tests")->default_val(false);
    build->add_flag("--only-tests", bCompileOnlyTests, "Compile only unit tests")->default_val(false);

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

        auto unit_path = getUnitName();
        
        if (callback)
            callback(*this);
    });
}

std::vector<DependencyDefinition> BuildCmd::getDependencies() const
{
    std::vector<DependencyDefinition> result;
    result.reserve(dependencies.size());

    for (const auto& [root, unitName, unitType, targetName] : dependencies)
        result.push_back({root, unitName, unitType, targetName});
    return result;
}

std::filesystem::path BuildCmd::getRootPath() const
{
    return rootPath;
}

std::string BuildCmd::getUnitName() const
{
    return relativeUnitName;
}

std::filesystem::path BuildCmd::getConfigFilePath() const
{
    return configFile;
}
std::string BuildCmd::getUnitType() const
{
    return unitType;
}

std::string BuildCmd::getTarget() const
{
    return target;
}

BuildCmd& BuildCmd::onBuild(std::function<void(const BuildCmd&)> callback)
{
    this->callback = callback;
    return *this;
}

std::string BuildCmd::GetTargetSystem() const
{
    if (!osTarget.empty())
        return osTarget;

#if defined(_WIN32)
    return "Windows";
#elif defined(__linux__)
    return "Linux";
#elif defined(__APPLE__)
    return "Mac";
#else
    return "";
#endif
}

std::string BuildCmd::GetTargetCpuArchitecture() const
{
    if (!cpuArchitectureTarget.empty())
        return cpuArchitectureTarget;

#if defined(__x86_64__) || defined(_M_X64)
    return "X86_64";
#elif defined(__aarch64__) || defined(_M_ARM64)
    return "ARM64";
#elif defined(__i386__) || defined(_M_IX86)
    return "X86";
#elif defined(__arm__) || defined(_M_ARM)
    return "ARM";
#else
    return "";
#endif
}

std::string BuildCmd::GetTargetCpu() const
{
    return cpuTarget;
}

std::string BuildCmd::GetTargetEnvironment() const
{
    if (!envTarget.empty())
        return envTarget;

#if defined(_WIN32) && defined(__MINGW32__)
    return "GNU";
#elif defined(_WIN32)
    return "MSVC";
#elif defined(__linux__)
    #if defined(OBT_LINUX_MUSL)
    return "MUSL";
    #else
    return "GNU";
    #endif
#elif defined(__APPLE__)
    return "Apple";
#else
    return "";
#endif
}

std::string BuildCmd::GetToolchain() const
{
    return toolchain;
}
