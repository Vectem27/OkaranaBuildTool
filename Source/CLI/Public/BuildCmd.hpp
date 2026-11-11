#pragma once

#include "CLI/CLI11.hpp"
#include <filesystem>
#include <string>
#include <tuple>
#include <vector>
#include <functional>

struct DependencyDefinition
{
    std::filesystem::path rootPath;
    std::string unitName;
    std::string unitType;
    std::string target;
};

class BuildCmd
{
public:
    BuildCmd(CLI::App* app);

    std::vector<DependencyDefinition> getDependencies() const;
    std::filesystem::path getRootPath() const;
    std::string getUnitName() const;
    std::filesystem::path getConfigFilePath() const;
    std::string getTarget() const;
    std::string getUnitType() const;

    std::string GetTargetSystem() const;
    std::string GetTargetCpuArchitecture() const;
    std::string GetTargetCpu() const;
    std::string GetTargetEnvironment() const;
    std::string GetToolchain() const;

    bool GetCompileUnitTests() const { return bCompileUnitTests || bCompileOnlyTests; }
    bool GetCompileOnlyTests() const { return bCompileOnlyTests; }

    BuildCmd& onBuild(std::function<void(const BuildCmd&)> callback);
private:
    std::vector<std::tuple<std::filesystem::path, std::string, std::string, std::string>> dependencies;
    std::filesystem::path rootPath;
    std::string relativeUnitName;
    std::string target;
    std::string unitType;

    std::string osTarget;
    std::string cpuArchitectureTarget;
    std::string envTarget;
    std::string cpuTarget;
    std::string toolchain;

    bool bCompileUnitTests{ false };
    bool bCompileOnlyTests{ false };

    std::filesystem::path configFile;
    std::function<void(const BuildCmd&)> callback;
};