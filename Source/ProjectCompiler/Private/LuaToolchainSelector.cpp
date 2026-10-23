#include "LuaToolchainSelector.hpp"
#include "CompilationException.hpp"

#include <filesystem>
#include <sol/sol.hpp>

using namespace OBT;

static sol::table ToolchainInputToSolTable(sol::state& lua, const TCInput& toolchainInput)
{
    sol::table input = lua.create_table();
    input["TargetOs"] = toolchainInput.targetOs;
    input["TargetArchitecture"] = toolchainInput.targetArchitecture;
    input["TargetEnv"] = toolchainInput.targetEnv;
    input["TargetCpu"] = toolchainInput.targetCpu;

    input["TargetLang"] = toolchainInput.language;


#if defined(_WIN32)
    input["SourceOs"] = "Windows";
#elif defined(__linux__)
    input["SourceOs"] = "Linux";
#elif defined(__APPLE__)
    input["SourceOs"] = "Mac";
#else
    input["SourceOs"] = "";
#endif

#if defined(__x86_64__) || defined(_M_X64)
    input["SourceArchitecture"] = "X86_64";
#elif defined(__aarch64__) || defined(_M_ARM64)
    input["SourceArchitecture"] = "ARM64";
#elif defined(__i386__) || defined(_M_IX86)
    input["SourceArchitecture"] = "X86";
#elif defined(__arm__) || defined(_M_ARM)
    input["SourceArchitecture"] = "ARM";
#else
    input["SourceArchitecture"] = "";
#endif

    return std::move(input);
}

std::string ToString(ToolchainCmdType type)
{
    switch (type)
    {
        case ToolchainCmdType::Compile: return "Compile";
        case ToolchainCmdType::Archive: return "Archive";
        case ToolchainCmdType::Link: return "Link";
        default: return "";
    }
}

std::filesystem::path LuaToolchainSelector::GetDefaultCommandScript(const TCInput& toolchainInput, ToolchainCmdType type) const
{
    if (!std::filesystem::is_regular_file(defaultSelectorScript))
        throw CompilationException("Failed to found : " + defaultSelectorScript.string());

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

    lua.safe_script_file(defaultSelectorScript.string());
    sol::protected_function GetDefaultToolchain = lua["GetDefaultToolchain"];

    sol::table input = ToolchainInputToSolTable(lua, toolchainInput);

    sol::protected_function_result result = GetDefaultToolchain(input);

    if (!result.valid())
    {
        sol::error error = result;
        throw CompilationException(std::string("Lua error: ") + error.what());
    }

    std::string toolchain = result;

    return GetCommandScript(toolchain, toolchainInput, type);
}

std::filesystem::path LuaToolchainSelector::GetCommandScript(const std::string& toolchainName, const TCInput& toolchainInput, ToolchainCmdType type) const
{
    std::filesystem::path selectorFile = toolchainSelectionDirectory / (toolchainName + ".lua");

    if (!std::filesystem::is_regular_file(selectorFile))
        throw CompilationException("Can't find : " + selectorFile.string());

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

    lua.safe_script_file(selectorFile.string());
    sol::protected_function CanSelectToolChain = lua["CanSelectToolChain"];
    sol::protected_function SelectToolChain = lua["SelectToolChain"];

    sol::table input = ToolchainInputToSolTable(lua, toolchainInput);

    // Test if can select toolchain

    {
        sol::protected_function_result result = CanSelectToolChain(input);

        if (!result.valid())
        {
            sol::error error = result;
            throw CompilationException(std::string("Lua error: ") + error.what());
        }

        bool bCanSelectToolchain = result;

        if (!bCanSelectToolchain)
            throw CompilationException("Can't select the toolchain : " + toolchainName);
    }

    // Get Command script file

    sol::protected_function_result result = SelectToolChain(input, ToString(type));

    if (!result.valid())
    {
        sol::error error = result;
        throw CompilationException(std::string("Lua error: ") + error.what());
    }

    std::string toolchainResString = result;

    std::filesystem::path tcCmdScriptFile = toolchainDirectory / toolchainResString;
    if (!std::filesystem::is_regular_file(tcCmdScriptFile))
        throw CompilationException("Can't find : " + tcCmdScriptFile.string());

    return tcCmdScriptFile;
}
