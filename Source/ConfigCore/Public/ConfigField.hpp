#pragma once

#include <ostream>
#include <variant>
#include "ConfigTypes.hpp"
#include "ConfigTable.hpp"

#define ADD_CONVERTION_OPERATOR(cppType, enumType) \
    operator cppType() const \
    { \
        if (type != enumType) \
            throw ConfigException("Field is not of type " + std::string(#cppType)); \
        return std::get<cppType>(data); \
    }

#define ADD_CHECK_FUNCTION(cppType, enumType) \
    ConfigField& Check(std::function<bool(cppType)> check) \
    { \
        if (type != enumType) \
            throw ConfigException("Field is not of type " + std::string(#cppType)); \
        if (!check(std::get<cppType>(data))) \
            throw ConfigException("Check failed for " + std::string(#cppType) + " field"); \
        return *this; \
    }

#define ADD_TRANSFORM_FUNCTION(cppType, enumType) \
    ConfigField& Transform(std::function<FieldDataType> transform) \
    { \
        if (type != enumType) \
            throw ConfigException("Field is not of type " + std::string(#cppType)); \
        cppType& value = std::get<cppType>(data); \
        data = transform(value); \
        return *this; \
    }

#define ADD_TYPE_FUNCTIONS(cppType, enumType) \
    ADD_CONVERTION_OPERATOR(cppType, enumType) \
    ADD_CHECK_FUNCTION(cppType, enumType) \
    ADD_TRANSFORM_FUNCTION(cppType, enumType)

namespace OBT
{
    using FieldDataType = std::variant<bool, int, float, std::string, ConfigTable>;

    class ConfigField
    {
    public:
        ConfigField(const std::variant<bool, int, float, std::string, ConfigTable>& data);
        ConfigField(const ConfigField& other) { Copy(other); }
        const ConfigField& operator=(const ConfigField& other) { Copy(other); return *this; }

        ADD_TYPE_FUNCTIONS(bool, ConfigFieldType::BOOL)
        ADD_TYPE_FUNCTIONS(int, ConfigFieldType::INT)
        ADD_TYPE_FUNCTIONS(float, ConfigFieldType::FLOAT)
        ADD_TYPE_FUNCTIONS(std::string, ConfigFieldType::STRING)
        ADD_TYPE_FUNCTIONS(ConfigTable, ConfigFieldType::TABLE) 

        ConfigTable& Check(std::function<bool(FieldDataType&)> check)
        {
            if (type != ConfigFieldType::TABLE)
                throw ConfigException("Field is not of type table");
            if (!check(data))
                throw ConfigException("Check failed for table field");
            return std::get<ConfigTable>(data);
        }

        ConfigField& Transform(std::function<FieldDataType(FieldDataType&)> transform) \
        {
            data = transform(data);
            return *this;
        }
        
        ConfigField& Each(std::function<void(const std::string&, const ConfigField&)> callback)
        {
            if (type != ConfigFieldType::TABLE)
                throw ConfigException("Field is not of type table");
            std::get<ConfigTable>(data).Each(callback);
            return *this;
        }

        ConfigFieldType GetType() const { return type; }

        friend std::ostream& operator<<(std::ostream& os, const ConfigField& field)
        {
            switch (field.type)
            {
            case ConfigFieldType::BOOL:
                os << (std::get<bool>(field.data) ? "true" : "false");
                break;
            case ConfigFieldType::INT:
                os << std::get<int>(field.data);
                break;
            case ConfigFieldType::FLOAT:
                os << std::get<float>(field.data);
                break;
            case ConfigFieldType::STRING:
                os << std::get<std::string>(field.data);
                break;
            // case ConfigFieldType::TABLE:
            //     os << std::get<ConfigTable>(field.data);
            //     break;
            default:
                throw ConfigException("Unknown field type");
            }
            return os;
        }

        ConfigField* Clone() const;

    protected: 
        void Copy(const ConfigField& other);

    private:
        std::variant<bool, int, float, std::string, ConfigTable> data;
        ConfigFieldType type;
    };
}

#undef ADD_CHECK_FUNCTION
#undef ADD_TRANSFORM_FUNCTION
#undef ADD_CONVERTION_OPERATOR