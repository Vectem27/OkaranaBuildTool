#include "CompileCommandManager.hpp"

#include <fstream>
#include <nlohmann/json.hpp>


using json = nlohmann::json;
using namespace OBT;


CompileCommandManager::CompileCommandManager(const std::filesystem::path& databasePath)
    : databasePath(databasePath)
{
}

void CompileCommandManager::Load(const std::filesystem::path& filePath)
{
    std::ifstream file(filePath);

    if (!file.is_open())
        return;

    json j;
    file >> j;

    if (!j.is_array())
        throw std::runtime_error("Invalid compilation database format.");

    commands.clear();

    for (const auto& entry : j)
    {
        CompilationCommand command;
        command.directory = entry.at("directory").get<std::string>();
        command.file = entry.at("file").get<std::string>();
        command.command = entry.at("command").get<std::string>();

        commands.push_back(std::move(command));
    }
}


void CompileCommandManager::AddCommand(const CompilationCommand& command)
{
    for (auto& existingCommand : commands)
    {
        if (existingCommand.directory == command.directory && existingCommand.file == command.file)
        {
            existingCommand.command = command.command;
            return;
        }
    }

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