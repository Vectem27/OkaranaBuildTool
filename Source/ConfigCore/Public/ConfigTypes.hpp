#pragma once

#include "CoreException.hpp"

namespace OBT
{
    enum class ConfigFieldType
    {
        BOOL,
        INT,
        FLOAT,
        STRING,
        TABLE
    };

    class ConfigError : public CoreException
    {
    public:
        ConfigError(const std::string& message) : CoreException(message) {}
    };
}