#pragma once

#include "ConfigField.hpp"
#include <variant>

namespace OBT
{
    namespace Checker
    {
        inline std::string IsBool(const ConfigFieldDataType& data)
        {
            return std::holds_alternative<bool>(data) ? "" : "Field is not of type bool";
        }

        inline std::string IsInt(const ConfigFieldDataType& data)
        {
            return std::holds_alternative<int>(data) ? "" : "Field is not of type int";
        }

        inline std::string IsFloat(const ConfigFieldDataType& data)
        {
            return std::holds_alternative<float>(data) ? "" : "Field is not of type float";
        }

        inline std::string IsString(const ConfigFieldDataType& data)
        {
            return std::holds_alternative<std::string>(data) ? "" : "Field is not of type string";
        }

        inline std::string IsTable(const ConfigFieldDataType& data)
        {
            return std::holds_alternative<ConfigTable>(data) ? "" : "Field is not of type table";
        }
    }
}