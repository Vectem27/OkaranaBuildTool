#include "ProjectLuaModuleCompiler.hpp"

#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <ostream>
#include <sol/sol.hpp>
#include <sol/state.hpp>
#include <sol/table.hpp>

#include "CompilationException.hpp"
#include "CompilationTypes.hpp"
#include "LuaToolchainSelector.hpp"
#include "Process.hpp"

#include <future>

#include "ProjectLuaCompilationOptimizer.hpp"
#include "CompileCommandManager.hpp"


using namespace OBT;

void ProjectLuaModuleCompiler::CompileModule(const ModuleCompilationInfo& info) const
{
    std::cout << "Start module compilation : " << info.moduleName << std::endl;

    TCInput tcInputs{
        .targetOs = info.target.operatingSystem,
        .targetArchitecture = info.target.cpuArchitecture,
        .targetEnv = info.target.env,
        .targetCpu = info.target.cpu,
        .language = info.moduleLangType
    };

    std::filesystem::path commandsScript;
    if (!info.moduleLangTypeToolchainOverride.empty())
        commandsScript = toolChainSelector.GetCommandScript(info.moduleLangTypeToolchainOverride, tcInputs);
    else
        commandsScript = toolChainSelector.GetDefaultCommandScript(tcInputs);

    if (commandsScript.empty())
        throw CompilationException("Failed choose the toolchain command script");

    if (!std::filesystem::is_regular_file(commandsScript))
        throw CompilationException("Failed to find the toolchain command script");


    sol::state lua;
    lua.open_libraries(
        sol::lib::base,
        sol::lib::table,
        sol::lib::string,
        sol::lib::math,
        sol::lib::io
    );

    lua.safe_script_file(commandsScript.string());
    sol::protected_function GetCompileCmd = lua["CreateCompileCmd"];
    sol::protected_function GetArchiveCmd = lua["CreateArchiveCmd"];
    sol::protected_function GetDependencies = lua["GetFileDependencies"];

    sol::table input = lua.create_table();
    input["Architecture"] = info.target.cpuArchitecture;
    input["Environment"] = info.target.env;
    input["System"] = info.target.operatingSystem;
    input["Cpu"] = info.target.cpu;
    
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
        undefinitions.add(def);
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

    sol::table objects = lua.create_table();

    std::vector<std::future<int>> futuresCompilations;

    ProjectLuaCompilationOptimizer compOptimizer;

    std::vector<std::tuple<FileCompilationInfo, FileOptInfo, bool>> filesToUpdate;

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

        FileOptInfo fileOptInfo{
            .inFile = fileInfo.inputFilePath,
            .outFile = fileInfo.outputFilePath,
            .compileOptions = cmd
        };


        if(compOptimizer.IsFileUpToDate(fileOptInfo))
        {
            std::cout << "Skipping compilation for " << fileInfo.inputFilePath << std::endl;
            filesToUpdate.push_back(std::make_tuple(fileInfo, fileOptInfo, false));
            continue;
        }

        filesToUpdate.push_back(std::make_tuple(fileInfo, fileOptInfo, true));

        objects.add(fileInfo.outputFilePath.string());
        
        futuresCompilations.emplace_back(std::async(
            std::launch::async,
            [cmd]()
            {
                return Process::Execute(cmd);
            }));
    } 

    bool bCanArchive = true;

    for (auto& future : futuresCompilations)
    {
        int result = future.get();
        if (result != EXIT_SUCCESS)
            bCanArchive = false;
    }

    for (auto& [fileInfo, fileOptInfo, bHasChanged] : filesToUpdate)
    {
        sol::protected_function_result result = GetDependencies(fileInfo.outputFilePath.string());
        if (!result.valid())
            continue;
            
        sol::table deps = result;
        for (std::size_t i= 1; i <= deps.size(); ++i)
            fileOptInfo.dependencies.emplace_back(deps[i].get<std::string>());

        if(bHasChanged)
            compOptimizer.UpdateFile(fileOptInfo);
        
        if (!this->commandManager)
            continue;

        this->commandManager->AddCommand({
            std::filesystem::absolute("."), fileInfo.inputFilePath, fileOptInfo.compileOptions
        });
    }

    if (!bCanArchive)
        throw CompilationException("Failed to compile module : " + info.moduleName);

    std::cout << "Creating the library" << std::endl;
    sol::table archiveInputs = lua.create_table();
    archiveInputs["OutDir"] = info.outputDir.string();
    archiveInputs["Library"] = info.moduleName;
    archiveInputs["Objects"] = objects;

    if (!std::filesystem::exists(info.outputDir))
        std::filesystem::create_directories(info.outputDir);

    sol::protected_function_result result = GetArchiveCmd(archiveInputs);

    if (!result.valid())
    {
        sol::error error = result;
        throw CompilationException(std::string("Lua error: ") + error.what());
    }

    std::string cmd = result;
    std::cout << "    Command : " << cmd << std::endl;

    if(Process::Execute(cmd) != EXIT_SUCCESS)
        throw CompilationException("Failed to archive module : " + info.moduleName);
}
