#pragma once

#include "IUnitLinker.hpp"
#include "CompilationTypes.hpp"

namespace OBT
{
    class ProjectLuaUnitLinker : public IUnitLinker
    {
    public:
        ProjectLuaUnitLinker() = default;

        virtual void LinkUnit(const UnitLinkInfo& info) const override;
    };
}