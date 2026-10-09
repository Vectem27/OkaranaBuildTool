#pragma once

#include "CoreException.hpp"

namespace OBT
{
    class BuildException : public CoreException
    {
    public:
        BuildException(const std::string& msg) : CoreException("Build exception: " + msg) {}
    };
}