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

    class LuaToolchainSelector
    {
    public:
        LuaToolchainSelector(
            const std::filesystem::path& toolchainDirectory, 
            const std::filesystem::path& toolchainSelectionDirectory, 
            const std::filesystem::path& defaultSelectorScript
        ) :
            toolchainDirectory(toolchainDirectory), 
            toolchainSelectionDirectory(toolchainSelectionDirectory), 
            defaultSelectorScript(defaultSelectorScript) 
        {}

        std::filesystem::path GetDefaultCommandScript(const TCInput& toolchainInput) const;
        std::filesystem::path GetCommandScript(const std::string& toolchainName, const TCInput& toolchainInput) const;

    private:
        std::filesystem::path toolchainDirectory;
        std::filesystem::path toolchainSelectionDirectory;
        std::filesystem::path defaultSelectorScript;
    };

}