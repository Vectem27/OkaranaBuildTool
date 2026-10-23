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

    std::filesystem::path compileScript;
    std::filesystem::path archiveScript;
    std::filesystem::path commonScript;

    commonScript = toolChainSelector.GetCommonScript();

    if (!info.moduleLangTypeToolchainOverride.empty())
    {
        compileScript = toolChainSelector.GetCommandScript(info.moduleLangTypeToolchainOverride, tcInputs, ToolchainCmdType::Compile);
        archiveScript = toolChainSelector.GetCommandScript(info.moduleLangTypeToolchainOverride, tcInputs, ToolchainCmdType::Archive);
    }
    else
    {
        compileScript = toolChainSelector.GetDefaultCommandScript(tcInputs, ToolchainCmdType::Compile);
        archiveScript = toolChainSelector.GetDefaultCommandScript(tcInputs, ToolchainCmdType::Archive);
    }
    if (compileScript.empty() || archiveScript.empty())
        throw CompilationException("Failed choose the toolchain command script");

    if (!std::filesystem::is_regular_file(compileScript))
        throw CompilationException("Failed to find the compile command script");
    if (!std::filesystem::is_regular_file(archiveScript))
        throw CompilationException("Failed to find the archive command script");

    if (!std::filesystem::is_regular_file(commonScript))
        throw CompilationException("Failed to find the common toolchain script");

    sol::state luaCompile, luaArchive;
    luaCompile.open_libraries(
        sol::lib::base,
        sol::lib::table,
        sol::lib::string,
        sol::lib::math,
        sol::lib::io,
        sol::lib::os,
        sol::lib::debug,
        sol::lib::package
    );

    luaArchive.open_libraries(
        sol::lib::base,
        sol::lib::table,
        sol::lib::string,
        sol::lib::math,
        sol::lib::io,
        sol::lib::os,
        sol::lib::debug,
        sol::lib::package
    );

    luaCompile.safe_script_file(commonScript.string());
    luaCompile.safe_script_file(compileScript.string());
    sol::protected_function GetCompileCmd = luaCompile["CreateCompileCmd"];
    sol::protected_function GetDependencies = luaCompile["GetFileDependencies"];

    luaArchive.safe_script_file(commonScript.string());
    luaArchive.safe_script_file(archiveScript.string());
    sol::protected_function GetArchiveCmd = luaArchive["CreateArchiveCmd"];

    sol::table input = luaCompile.create_table();
    input["Architecture"] = info.target.cpuArchitecture;
    input["Environment"] = info.target.env;
    input["System"] = info.target.operatingSystem;
    input["Cpu"] = info.target.cpu;
    
    input["Debug"] = info.addDebugInfo;
    input["Optimisation"] = info.optimisationLevelOverride;
    input["FloatingPoint"] = info.floatingPointModelOverride;
    input["Shared"] = info.bCompileForSharedUnit;

    sol::table definitions = luaCompile.create_table();
    for(const auto& def : info.definitions)
        definitions[def.first] = def.second;
    input["Definitions"] = definitions;

    sol::table undefinitions = luaCompile.create_table();
    for(const auto& def : info.undefinitions)
        undefinitions.add(def);
    input["Undefinitions"] = undefinitions;

    sol::table includePaths = luaCompile.create_table();
    for(const auto& path : info.includePaths)
        includePaths.add(path.string());
    input["IncludePaths"] = includePaths;

    sol::table systemIncludePaths = luaCompile.create_table();
    for(const auto& path : info.systemIncludePaths)
        systemIncludePaths.add(path.string());
    input["SystemIncludePaths"] = systemIncludePaths;

    sol::table forcedIncludes = luaCompile.create_table();
    for(const auto& path : info.forcedIncludes)
        forcedIncludes.add(path.string());
    input["ForcedIncludes"] = forcedIncludes;

    sol::table additionalInformation = luaCompile.create_table();
    for (const auto& [key, value] : info.additionalInformation)
    {
        additionalInformation[key] = value;
    }
    input["AdditionalInformation"] = additionalInformation;

    sol::table objects = luaCompile.create_table();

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
    sol::table archiveInputs = luaArchive.create_table();
    archiveInputs["OutDir"] = info.outputDir.string();
    archiveInputs["Library"] = info.moduleName;
    archiveInputs["Objects"] = objects;

    archiveInputs["Architecture"] = info.target.cpuArchitecture;
    archiveInputs["Environment"] = info.target.env;
    archiveInputs["System"] = info.target.operatingSystem;
    archiveInputs["Cpu"] = info.target.cpu;

    sol::table arAdditionalInformation = luaArchive.create_table();
    for (const auto& [key, value] : info.additionalInformation)
    {
        arAdditionalInformation[key] = value;
    }
    archiveInputs["AdditionalInformation"] = arAdditionalInformation;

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
