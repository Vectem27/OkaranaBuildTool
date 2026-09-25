#pragma once

#include "CompilationTypes.hpp"

namespace OBT
{
    class IModuleCompiler
    {
    public:
        virtual ~IModuleCompiler() = default;

        virtual void CompileModule(const ModuleCompilationInfo& info) const = 0;
    };
}