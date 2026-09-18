#include "ProjectLuaModuleCompiler.hpp"

#include <filesystem>
#include <iostream>
#include <ostream>
#include <sol/sol.hpp>
#include <sol/state.hpp>
#include <sol/table.hpp>

#include "CompilationException.hpp"


using namespace OBT;

void ProjectLuaModuleCompiler::CompileModule(const ModuleCompilationInfo& info)
{
    std::cout << "Start module compilation : " << info.output << std::endl;

    sol::state lua;
    lua.open_libraries(
        sol::lib::base,
        sol::lib::table,
        sol::lib::string,
        sol::lib::math
    );

    lua.safe_script_file(std::filesystem::absolute("./Resources/ToolChains/example-linux-clang.lua"));
    sol::protected_function GetCompileCmd = lua["CreateCompileCmd"];

    sol::table input = lua.create_table();
    input["Architecture"] = info.target.cpuArchitecture;
    input["Debug"] = info.addDebugInfo;
    input["Optimisation"] = info.optimisationLevelOverride;
    input["FloatingPoint"] = info.floatingPointModelOverride;
    input["Shared"] = info.bCompileForSharedUnit;

    sol::table definitions = lua.create_table();
    for(const auto& def : info.definitions)
        definitions[def.first] = def.second;
    input["Definitions"] = definitions;

    sol::table undefinitions = lua.create_table();
    for(const auto& def : info.undefinitions)
        definitions[def.first] = def.second;
    input["Undefinitions"] = definitions;

    sol::table includePaths = lua.create_table();
    for(const auto& path : info.includePaths)
        includePaths.add(path.string());
    input["IncludePaths"] = includePaths;

    sol::table systemIncludePaths = lua.create_table();
    for(const auto& path : info.systemIncludePaths)
        systemIncludePaths.add(path.string());
    input["SystemIncludePaths"] = systemIncludePaths;

    sol::table forcedIncludes = lua.create_table();
    for(const auto& path : info.forcedIncludes)
        forcedIncludes.add(path.string());
    input["ForcedIncludes"] = forcedIncludes;

    for (const auto& fileInfo : info.filesToCompile)
    {
        input["Language"] = fileInfo.language;
        input["InFile"] = fileInfo.inputFilePath.string();
        input["OutFile"] = fileInfo.outputFilePath.string();

        if(!std::filesystem::exists(fileInfo.outputFilePath.parent_path()))
            std::filesystem::create_directories(fileInfo.outputFilePath.parent_path());

        std::cout << "    Compiling : " << fileInfo.inputFilePath << std::endl;
        sol::protected_function_result result = GetCompileCmd(input);

        if (!result.valid())
        {
            sol::error error = result;
            throw CompilationException(std::string("Lua error: ") + error.what());
        }

        std::string cmd = result;
        std::cout << "    Command : " << cmd << std::endl;
    } 
}
