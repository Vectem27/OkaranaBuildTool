#pragma once

#include <string>

namespace OBT
{
    class IModuleCompiler;
    class IModuleManager;
    class IUnitLinker;
    class IUnitManager;
    class IBuildConfigManager;
}

class AppUnitCompiler
{
public:
    AppUnitCompiler( 
        const OBT::IBuildConfigManager& configManager,
        const OBT::IModuleCompiler& modCompiler, const OBT::IModuleManager& modManager,
        const OBT::IUnitManager& unitManager,
        const OBT::IUnitLinker& linker);

    void CompileUnit(const std::string& unitName);

private:
    const OBT::IBuildConfigManager& configManager;
    const OBT::IModuleCompiler& modCompiler;
    const OBT::IModuleManager& modManager;
    const OBT::IUnitLinker& linker;
    const OBT::IUnitManager& unitManager;
};

