#pragma once

#include <stdexcept>

namespace OBT
{
    class ConfigException : public std::runtime_error
    {
    public:
        ConfigException(const std::string& message)
            : std::runtime_error(message)
        {
        }
    };


    enum class ConfigFieldType
    {
        BOOL,
        INT,
        FLOAT,
        STRING,
        TABLE
    };
}