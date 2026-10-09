#include "CompileCommandManager.hpp"

#include <fstream>
#include <nlohmann/json.hpp>


using json = nlohmann::json;
using namespace OBT;


CompileCommandManager::CompileCommandManager(const std::filesystem::path& databasePath)
    : databasePath(databasePath)
{
}

void CompileCommandManager::AddCommand(const CompilationCommand& command)
{
    commands.push_back(command);
}

void CompileCommandManager::Save() const
{
    json j;
    for (const auto& command : commands)
    {
        j.push_back({
            {"directory", command.directory.string()},
            {"file", command.file.string()},
            {"command", command.command}
        });
    }

    std::ofstream file(databasePath);
    file << j.dump(4);
}