#include "ProjectLuaUnitLinker.hpp"
#include "CompilationException.hpp"
#include "CompilationTypes.hpp"
#include "FileHelper.hpp"
#include "Process.hpp"
#include <filesystem>
#include <iostream>

#include <sol/sol.hpp>

using namespace OBT;

void ProjectLuaUnitLinker::LinkUnit(const UnitLinkInfo& info) const
{
    std::cout << "Start unit link : " << info.unitName << std::endl;

    TCInput tcInputs{
        .targetOs = info.target.operatingSystem,
        .targetArchitecture = info.target.cpuArchitecture,
        .targetEnv = info.target.env,
        .targetCpu = info.target.cpu,
        .language = "LINK"
    };

    std::filesystem::path commandsScript;
    std::filesystem::path commonScript;

    commonScript = toolChainSelector.GetCommonScript();

    if (!info.unitLinkToolchainOverride.empty())
        commandsScript = toolChainSelector.GetCommandScript(info.unitLinkToolchainOverride, tcInputs, ToolchainCmdType::Link);
    else
        commandsScript = toolChainSelector.GetDefaultCommandScript(tcInputs, ToolchainCmdType::Link);

    if (commandsScript.empty())
        throw CompilationException("Failed choose the toolchain command script");

    if (!std::filesystem::is_regular_file(commandsScript))
        throw CompilationException("Failed to find the toolchain command script");

    if (!std::filesystem::is_regular_file(commonScript))
        throw CompilationException("Failed to find the common toolchain script");

    sol::state lua;
    lua.open_libraries(
        sol::lib::base,
        sol::lib::table,
        sol::lib::string,
        sol::lib::math,
        sol::lib::io,
        sol::lib::os,
        sol::lib::debug,
        sol::lib::package
    );

    lua.safe_script_file(commonScript.string());
    lua.safe_script_file(commandsScript.string());
    sol::protected_function GetLinkCmd = lua["CreateLinkCmd"];

    if (!std::filesystem::exists(info.outputDir))
        std::filesystem::create_directories(info.outputDir);

    sol::table input = lua.create_table();
    input["OutputName"] = info.unitName;
    input["OutputDir"] = info.outputDir.string();
    
    input["Architecture"] = info.target.cpuArchitecture;
    input["Environment"] = info.target.env;
    input["System"] = info.target.operatingSystem;
    input["Cpu"] = info.target.cpu;

    input["Debug"] = info.addDebugInfo;
    input["Optimisation"] = info.optimisationLevelOverride;
    input["LinkType"] = info.linkType == LinkType::SHARED ? "Shared" : "Executable";
    
    sol::table runPaths = lua.create_table();
    for (const auto& path : info.runPaths)
        runPaths.add(path.string());

    input["RunPaths"] = runPaths;

    sol::table objects = lua.create_table();
    input["Objects"] = objects;

    sol::table libPaths = lua.create_table();
    for (const auto& path : info.additionalLibraryDirs)
        libPaths.add(path.string());
    input["LibPaths"] = libPaths;

    sol::table libs = lua.create_table();
    for (const auto& grp : info.libGroups)
    {
        if (grp.empty())
            continue;

        sol::table libGroup = lua.create_table();
        for (const auto& [lib, libInfo] : grp)
        {
            sol::table libInfoTable = lua.create_table();
            libInfoTable["ExportAll"] = libInfo.bExportAll;
            libInfoTable["Directory"] = libInfo.directory.string();

            libGroup[lib] = libInfoTable;
        }
        libs.add(libGroup);
    }
    input["Libs"] = libs;

    sol::table sharedLibs = lua.create_table();
    for(const auto& lib : info.sharedLibs)
        sharedLibs.add(lib);
    input["SharedLibs"] = sharedLibs;

    sol::table additionalInformation = lua.create_table();
    for (const auto& [key, value] : info.additionalInformation)
    {
        additionalInformation[key] = value;
    }
    input["AdditionalInformation"] = additionalInformation;


    sol::protected_function_result result = GetLinkCmd(input);

    if (!result.valid())
    {
        sol::error error = result;
        throw CompilationException(std::string("Lua error: ") + error.what());
    }

    std::string cmd = result;
    std::cout << "    Command : " << cmd << std::endl;

    if(Process::Execute(cmd) != EXIT_SUCCESS)
        throw CompilationException("Failed to link unit : " + info.unitName);
}
