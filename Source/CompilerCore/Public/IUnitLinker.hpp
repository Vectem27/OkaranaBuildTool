#pragma once

#include "CompilationTypes.hpp"

namespace OBT
{
    class IUnitLinker
    {
    public:
        virtual ~IUnitLinker() = default;

        virtual void LinkUnit(const UnitLinkInfo& info) const = 0;
    };
}