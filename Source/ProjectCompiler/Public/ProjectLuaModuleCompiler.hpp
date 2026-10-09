#pragma once

#include "IModuleCompiler.hpp"

namespace OBT
{
    class CompileCommandManager;
    class ProjectLuaModuleCompiler : public IModuleCompiler
    {
    public:
        ProjectLuaModuleCompiler() = default;
        void SetCompileCommandManager(CompileCommandManager* commandManager) { this->commandManager = commandManager; }
        virtual void CompileModule(const ModuleCompilationInfo& info) const override;

    private:
        CompileCommandManager* commandManager = nullptr;
    };
}