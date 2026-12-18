#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace OBT
{
    struct CompilationCommand
    {
        std::filesystem::path directory;
        std::filesystem::path file;
        std::string command;
    };

    class CompileCommandManager
    {
    public:
        explicit CompileCommandManager(const std::filesystem::path& databasePath);

        void Load(const std::filesystem::path& file);
        void AddCommand(const CompilationCommand& command);
        void Save() const;

    private:
        std::filesystem::path databasePath;
        std::vector<CompilationCommand> commands;
    };
}