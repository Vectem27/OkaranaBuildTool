#include "LuaConfigReader.hpp"
#include "CoreException.hpp"
#include <filesystem>


using namespace OBT;

LuaConfigReader::LuaConfigReader()
{
    sol::state* luaState = new sol::state();
    lua = luaState;
    lua->open_libraries(
        sol::lib::base, sol::lib::table, sol::lib::math, sol::lib::string, 
        sol::lib::coroutine, sol::lib::io, sol::lib::os, sol::lib::debug,
        sol::lib::package
    );

    lua->set_function("DirectoryExists", [](const std::string& path)
    {
        return std::filesystem::is_directory(path);
    });

    lua->set_function("CreateDirectories", [](const std::string& path)
    {
        std::filesystem::create_directories(path);
    });

    lua->set_function("ListFiles", [](const std::string& directory)
    {
        std::vector<std::string> files;

        for (const auto& entry : std::filesystem::directory_iterator(std::filesystem::path(directory)))
        {
            if (entry.is_regular_file())
                files.push_back(entry.path().string());
        }

        return files;
    });

    lua->set_function("Copy", [](const std::string& sourcePath, const std::string& destPath, bool bUpdate = false)
    {
        namespace fs = std::filesystem;

        try
        {
            const fs::path source(sourcePath);
            const fs::path destination(destPath);

            if (!fs::exists(source))
                return false;

            if (fs::is_directory(source))
            {
                fs::create_directories(destination);

                fs::copy(
                    source,
                    destination,
                    fs::copy_options::recursive |
                    (bUpdate ? fs::copy_options::update_existing : fs::copy_options::overwrite_existing)
                );
            }
            else if (fs::is_regular_file(source))
            {
                if (!destination.parent_path().empty())
                    fs::create_directories(destination.parent_path());

                fs::copy_file(
                    source,
                    destination,
                    (bUpdate ? fs::copy_options::update_existing : fs::copy_options::overwrite_existing)
                );
            }
            else
                return false;

            return true;
        }
        catch (const fs::filesystem_error&)
        {
            return false;
        }
    });
}

LuaConfigReader::~LuaConfigReader()
{
    delete lua;
}

void LuaConfigReader::Read(std::filesystem::path filePath)
{
    if (!std::filesystem::exists(filePath))
        throw BadFileException("File not found: " + filePath.string());

    if (!std::filesystem::is_regular_file(filePath))
        throw BadFileException("File is not a regular file: " + filePath.string());

    lua->safe_script_file(filePath.string());
}

ConfigField& LuaConfigReader::GetField(const std::string& fieldName)
{
    auto it = fields.find(fieldName);
    if (it == fields.end())
        return SetField(fieldName, BuildField(fieldName, *lua));
    
    return fields.at(fieldName);
}

ConfigField& LuaConfigReader::SetField(const std::string& fieldName, const ConfigField& field)
{
    auto [it, inserted] = fields.insert_or_assign(fieldName, field);
    return it->second;
}

void LuaConfigReader::AddField(const std::string& fieldName, const ConfigField& field)
{
    InjectField(*lua, fieldName, field);
    SetField(fieldName, field);
}

