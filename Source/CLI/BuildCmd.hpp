#pragma once

#include "CLI/CLI11.hpp"
#include <filesystem>
#include <string>
#include <tuple>
#include <vector>

class BuildCmd
{
public:
    BuildCmd(CLI::App* app)
    {
        auto* build = app->add_subcommand("build", "Build the project");

        build->add_option(
                "-d,--dependancy",
                dependancies,
                "root-path unit-name target-name (répétable)")
            ->check(CLI::ExistingDirectory.application_index(0));

        build->callback([this] {
            for (const auto& [root, unit_name, target_name] : this->dependancies)
            {
                auto unit_path = root / unit_name;
                if (!std::filesystem::exists(unit_path) || !std::filesystem::is_regular_file(unit_path))
                {
                    throw CLI::ValidationError(
                        "--dependancy",
                        "le fichier unit '" + unit_path.string() + "' n'existe pas"
                    );
                }
            }
        });
    }

private:
    std::vector<std::tuple<std::filesystem::path, std::filesystem::path, std::string>> dependancies;
    std::filesystem::path rootPath;
    std::filesystem::path relativeUnitFile;
    std::string target;
    std::filesystem::path configFile;
};