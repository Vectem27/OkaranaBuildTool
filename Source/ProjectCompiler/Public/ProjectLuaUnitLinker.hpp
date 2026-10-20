#pragma once

#include "IUnitLinker.hpp"
#include "CompilationTypes.hpp"
#include "LuaToolchainSelector.hpp"

namespace OBT
{
    class ProjectLuaUnitLinker : public IUnitLinker
    {
    public:
        ProjectLuaUnitLinker(LuaToolchainSelector toolChainSelector) : toolChainSelector(toolChainSelector) {}

        virtual void LinkUnit(const UnitLinkInfo& info) const override;

    private:
        LuaToolchainSelector toolChainSelector;
    };
}