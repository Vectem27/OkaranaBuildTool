#pragma once

#include "IModuleCompiler.hpp"
#include "CompilationTypes.hpp"

namespace OBT
{
    class ProjectLuaUnitLinker : public IModuleCompiler
    {
    public:
        ProjectLuaUnitLinker() = default;

        virtual void LinkUnit(const UnitLinkInfo& info) override;
    };
}