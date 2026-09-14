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

    std::vector<BuildDependency> dependencies;
};

class App
{
public:
    App() = default;

    void Build(const AppBuildData& buildData);
};