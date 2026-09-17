#pragma once

#include "CoreException.hpp"

namespace OBT
{
    class CompilationException : public CoreException
    {
    public:
        CompilationException(const std::string& msg) : CoreException("Compilation exception: " + msg) {}
    };
}