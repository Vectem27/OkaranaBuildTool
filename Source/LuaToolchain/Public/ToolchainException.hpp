#pragma once

#include "CoreException.hpp"

namespace OBT
{
    class ToolchainException : public CoreException
    {
    public:
        ToolchainException(const std::string& msg) : CoreException("Compilation exception: " + msg) {}
    };
}