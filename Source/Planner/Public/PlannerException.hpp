#pragma once

#include "CoreException.hpp"

namespace OBT
{
    class PlannerException : public CoreException
    {
    public:
        PlannerException(const std::string& msg) : CoreException("Compilation exception: " + msg) {}
    };
}