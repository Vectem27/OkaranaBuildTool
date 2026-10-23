#pragma once

#include <filesystem>

namespace OBT
{
    struct TCInput
    {
        std::string targetOs;
        std::string targetArchitecture;
        std::string targetEnv;
        std::string targetCpu;


        std::string language;
    };

    enum class ToolchainCmdType
    {
        Compile,
        Archive,
        Link,
    };

    class LuaToolchainSelector
    {
    public:
        LuaToolchainSelector(
            const std::filesystem::path& toolchainDirectory, 
            const std::filesystem::path& toolchainSelectionDirectory, 
            const std::filesystem::path& defaultSelectorScript,
            const std::filesystem::path& toolchainCommonScript
        ) :
            toolchainDirectory(toolchainDirectory), 
            toolchainSelectionDirectory(toolchainSelectionDirectory), 
            defaultSelectorScript(defaultSelectorScript),
            toolchainCommonScript(toolchainCommonScript)
        {}

        std::filesystem::path GetCommonScript() const { return toolchainCommonScript; }
        std::filesystem::path GetDefaultCommandScript(const TCInput& toolchainInput, ToolchainCmdType type) const;
        std::filesystem::path GetCommandScript(const std::string& toolchainName, const TCInput& toolchainInput, ToolchainCmdType type) const;

    private:
        std::filesystem::path toolchainDirectory;
        std::filesystem::path toolchainSelectionDirectory;
        std::filesystem::path defaultSelectorScript;
        std::filesystem::path toolchainCommonScript;
    };

}