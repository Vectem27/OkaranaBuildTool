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