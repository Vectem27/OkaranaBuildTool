#pragma once

#include "CLI/CLI11.hpp"
#include <filesystem>
#include <string>
#include <tuple>
#include <vector>
#include <functional>

struct DependancyDefinition
{
    std::filesystem::path rootPath;
    std::filesystem::path relativeUnitFile;
    std::string target;
};

class BuildCmd
{
public:
    BuildCmd(CLI::App* app);

    std::vector<DependancyDefinition> getDependancies() const;
    std::filesystem::path getRootPath() const;
    std::filesystem::path getUnitFilePath() const;
    std::filesystem::path getConfigFilePath() const;
    std::string getTarget() const;

    BuildCmd& onBuild(std::function<void(const BuildCmd&)> callback);
private:
    std::vector<std::tuple<std::filesystem::path, std::filesystem::path, std::string>> dependancies;
    std::filesystem::path rootPath;
    std::filesystem::path relativeUnitFile;
    std::string target;
    std::filesystem::path configFile;
    std::function<void(const BuildCmd&)> callback;
};