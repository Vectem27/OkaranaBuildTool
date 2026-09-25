#pragma once

#include "IModuleCompiler.hpp"

namespace OBT
{
    class ProjectLuaModuleCompiler : public IModuleCompiler
    {
    public:
        ProjectLuaModuleCompiler() = default;

        virtual void CompileModule(const ModuleCompilationInfo& info) const override;
    };
}