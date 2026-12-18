#pragma once

#include <filesystem>
#include <vector>

struct BuildDependency
{
    std::filesystem::path rootPath;
    std::string unitName;
    std::string unitType;
    std::string target;
};

struct AppBuildData
{
    std::filesystem::path configFile;

    std::filesystem::path rootPath;
    std::string unitName;
    std::string unitType;
    std::string target;

    std::string osTarget;
    std::string cpuArchitectureTarget;
    std::string envTarget;
    std::string cpuTarget;

    std::string toolchain;

    std::vector<BuildDependency> dependencies;

    bool bCompileUnitTests = false;
};

class App
{
public:
    App() = default;

    void Build(const AppBuildData& buildData);
};