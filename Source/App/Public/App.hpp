#pragma once

#include <filesystem>
#include <vector>

struct BuildDependency
{
    std::filesystem::path rootPath;
    std::filesystem::path unitFilePath;
    std::string target;
};

struct BuildData
{
    std::filesystem::path configFile;

    std::filesystem::path rootPath;
    std::filesystem::path unitFileFilePath;
    std::string target;

    std::vector<BuildDependency> dependencies;
};

class App
{
public:
    App() = default;

    void Build(const BuildData& buildData);
};