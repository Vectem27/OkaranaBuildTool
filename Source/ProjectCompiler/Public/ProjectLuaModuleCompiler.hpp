#pragma once

#include "IModuleCompiler.hpp"
#include "LuaToolchainSelector.hpp"

namespace OBT
{
    class CompileCommandManager;
    class ProjectLuaModuleCompiler : public IModuleCompiler
    {
    public:
        ProjectLuaModuleCompiler(LuaToolchainSelector toolChainSelector) : toolChainSelector(toolChainSelector) {}

        void SetCompileCommandManager(CompileCommandManager* commandManager) { this->commandManager = commandManager; }
        virtual void CompileModule(const ModuleCompilationInfo& info) const override;

    private:
        CompileCommandManager* commandManager = nullptr;
        LuaToolchainSelector toolChainSelector;
    };
}