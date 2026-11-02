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
#include "MetaFileHelper.hpp"

#include <future>
#include <vector>

#include "ProjectLuaCompilationOptimizer.hpp"
#include "CompileCommandManager.hpp"
#include <fstream>
#include <unordered_set>

using namespace OBT;

#define fs std::filesystem

void UpdateArchiveInfo(fs::path archiInfoFile, const std::vector<std::string>& objectFiles) 
{
    if (!fs::exists(archiInfoFile))
        fs::create_directories(archiInfoFile.parent_path());

    std::ofstream file(archiInfoFile, std::ios::trunc);
    if (!file.is_open())
        return;

    for (const auto& objectFile : objectFiles)
        file << objectFile << std::endl;

    file.close();
}

std::vector<std::string> GetArchiveInfoObjects(fs::path archiInfoFile)
{
    std::vector<std::string> objectFiles;

    if (!fs::is_regular_file(archiInfoFile))
        return objectFiles;

    std::ifstream file(archiInfoFile);
    if (!file.is_open())
        return objectFiles;

    std::string line;
    while (std::getline(file, line))
    {
        if (!line.empty())
            objectFiles.push_back(line);
    }
    file.close();

    return objectFiles;
}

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

    fs::path compileScript;
    fs::path archiveScript;
    fs::path commonScript;

    commonScript = toolChainSelector.GetCommonScript();

    MetaFileHelper metaFileHelper(info.outputDir / "build.meta", true);

    std::string toolchainName = info.toolchainOverride;
    if (toolchainName.empty())
        toolchainName = metaFileHelper.GetMetaDataValue("TOOLCHAIN");
    else if (toolchainName != metaFileHelper.GetMetaDataValue("TOOLCHAIN"))
        throw CompilationException("Toolchain override does not match the one in the build meta file");


    if (toolchainName.empty())
        toolchainName = toolChainSelector.GetDefaultToolchain(tcInputs);

    if (toolchainName.empty())
        throw CompilationException("Failed to determine the toolchain");

    compileScript = toolChainSelector.GetCommandScript(toolchainName, tcInputs, ToolchainCmdType::Compile);
    archiveScript = toolChainSelector.GetCommandScript(toolchainName, tcInputs, ToolchainCmdType::Archive);
    
    if (compileScript.empty() || archiveScript.empty())
        throw CompilationException("Failed choose the toolchain command script");

    if (!fs::is_regular_file(compileScript))
        throw CompilationException("Failed to find the compile command script");
    if (!fs::is_regular_file(archiveScript))
        throw CompilationException("Failed to find the archive command script");

    if (!fs::is_regular_file(commonScript))
        throw CompilationException("Failed to find the common toolchain script");

    metaFileHelper.SetMetaDataValue("TOOLCHAIN", toolchainName);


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
    sol::protected_function GetCreateArchiveCmd = luaArchive["CreateArchiveCmd"];
    sol::protected_function GetRemoveArchiveObjectsCmd = luaArchive["RemoveArchiveObjectsCmd"];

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
        std::filesystem::path outputFilePath = info.objectOutputDir / fileInfo.outputFileName;
        input["Language"] = fileInfo.language;
        input["InFile"] = fileInfo.inputFilePath.string();
        input["OutFile"] = outputFilePath.string();
        if (info.languageStandardOverride.contains(fileInfo.language))
            input["LanguageStandard"] = info.languageStandardOverride.at(fileInfo.language);

        if(!fs::exists(outputFilePath.parent_path()))
            fs::create_directories(outputFilePath.parent_path());

        std::cout << "    Compiling : " << fileInfo.inputFilePath << std::endl;
        sol::protected_function_result result = GetCompileCmd(input);

        if (!result.valid())
        {
            sol::error error = result;
            throw CompilationException(std::string("Lua error: ") + error.what());
        }

        std::string cmd = result;
#ifdef ENABLE_COMMANDS_PRINT
        std::cout << "    Command : " << cmd << std::endl;
#endif
        FileOptInfo fileOptInfo{
            .inFile = fileInfo.inputFilePath,
            .outFile = outputFilePath,
            .compileOptions = cmd
        };


        if(compOptimizer.IsFileUpToDate(fileOptInfo))
        {
            std::cout << "Skipping compilation for " << fileInfo.inputFilePath << std::endl;
            filesToUpdate.push_back(std::make_tuple(fileInfo, fileOptInfo, false));
            continue;
        }

        filesToUpdate.push_back(std::make_tuple(fileInfo, fileOptInfo, true));

        objects.add(outputFilePath.string());
        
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
        sol::protected_function_result result = GetDependencies(fileOptInfo.outFile.string());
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
            fs::absolute("."), fileInfo.inputFilePath, fileOptInfo.compileOptions
        });
    }





    fs::path archiveInfoPath = info.libOutputDir / (info.moduleName + ".meta");

    std::vector<std::string> oldObjectFiles = GetArchiveInfoObjects(archiveInfoPath.string());
    std::vector<std::string> newObjectFiles;

    // Check removed archive objects

    for (const auto& fileInfo : info.filesToCompile)
    {
        std::string objectFile = (info.objectOutputDir / fileInfo.outputFileName).filename().string();
        newObjectFiles.push_back(objectFile);
    }


    // Get removed objects
    std::unordered_set<std::string> removedObjectSet;

    std::sort(oldObjectFiles.begin(), oldObjectFiles.end());
    std::sort(newObjectFiles.begin(), newObjectFiles.end());

    std::set_difference(
        oldObjectFiles.begin(), oldObjectFiles.end(),
        newObjectFiles.begin(), newObjectFiles.end(),
        std::inserter(removedObjectSet, removedObjectSet.end())
    );

    // Update archive info


    UpdateArchiveInfo(archiveInfoPath.string(), newObjectFiles);

    // Remove archive objects
    if (!removedObjectSet.empty())
    {
        sol::table removedArchiveInputs = luaArchive.create_table();
        removedArchiveInputs["OutDir"] = info.libOutputDir.string();
        removedArchiveInputs["Library"] = info.moduleName;
            
        removedArchiveInputs["Architecture"] = info.target.cpuArchitecture;
        removedArchiveInputs["Environment"] = info.target.env;
        removedArchiveInputs["System"] = info.target.operatingSystem;
        removedArchiveInputs["Cpu"] = info.target.cpu;

        sol::table removedObjectsTable = luaCompile.create_table();
        for (const auto& objectFile : removedObjectSet)
        {
            removedObjectsTable.add((info.objectOutputDir / objectFile).string());
            for (const fs::directory_entry& Entry : fs::directory_iterator(info.objectOutputDir))
            {
                if (!Entry.is_regular_file())
                    continue;
                if (Entry.path().filename() == objectFile || Entry.path().stem() == objectFile)
                    fs::remove(Entry.path());
            }
        }

        removedArchiveInputs["Objects"] = removedObjectsTable;

        sol::protected_function_result removeObjectsResult = GetRemoveArchiveObjectsCmd(removedArchiveInputs);

        if (!removeObjectsResult.valid())
        {
            sol::error error = removeObjectsResult;
            throw CompilationException(std::string("Lua error: ") + error.what());
        }

        std::string removeObjectsCmd = removeObjectsResult;
#ifdef ENABLE_COMMANDS_PRINT
        std::cout << "    Command : " << removeObjectsCmd << std::endl;
#endif
        if(Process::Execute(removeObjectsCmd) != EXIT_SUCCESS)
            throw CompilationException("Failed to archive module : " + info.moduleName);

    }


        
    // Archive objects

    if (!bCanArchive)
        throw CompilationException("Failed to compile module : " + info.moduleName);

    std::cout << "Creating the library" << std::endl;
    sol::table archiveInputs = luaArchive.create_table();
    archiveInputs["OutDir"] = info.libOutputDir.string();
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

    if (!fs::exists(info.libOutputDir))
        fs::create_directories(info.libOutputDir);

    sol::protected_function_result result = GetCreateArchiveCmd(archiveInputs);

    if (!result.valid())
    {
        sol::error error = result;
        throw CompilationException(std::string("Lua error: ") + error.what());
    }

    std::string cmd = result;
#ifdef ENABLE_COMMANDS_PRINT
    std::cout << "    Command : " << cmd << std::endl;
#endif
    if(Process::Execute(cmd) != EXIT_SUCCESS)
        throw CompilationException("Failed to archive module : " + info.moduleName);
}
