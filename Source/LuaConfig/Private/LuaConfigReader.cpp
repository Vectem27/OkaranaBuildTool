#include "LuaConfigReader.hpp"


using namespace OBT;

LuaConfigReader::LuaConfigReader()
{
    sol::state* luaState = new sol::state();
    lua = luaState;
    lua->open_libraries(
        sol::lib::base, sol::lib::table, sol::lib::math, sol::lib::string, 
        sol::lib::coroutine, sol::lib::io, sol::lib::os, sol::lib::debug
    );
}

LuaConfigReader::~LuaConfigReader()
{
    delete lua;
}

void LuaConfigReader::Read(std::filesystem::path filePath)
{
    if (!std::filesystem::exists(filePath))
        throw ConfigException("File not found: " + filePath.string());

    if (!std::filesystem::is_regular_file(filePath))
        throw ConfigException("File is not a regular file: " + filePath.string());

    lua->safe_script_file(filePath.string());
}
