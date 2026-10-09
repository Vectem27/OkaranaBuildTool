#pragma once 

#include <filesystem>
#include <vector>

class Process
{
public:
    static int Execute(const std::filesystem::path& executable,
        const std::vector<std::string>& arguments);

    static int Execute(const std::string& command);
};