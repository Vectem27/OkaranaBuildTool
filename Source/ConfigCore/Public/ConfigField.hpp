#pragma once

#include <exception>
#include <variant>
#include <ostream>
#include "ConfigTypes.hpp"
#include "ConfigTable.hpp"

#define ADD_CONVERTION_OPERATOR(cppType, enumType) \
    operator cppType() const \
    { \
        if (type != enumType) \
            throw ConfigError("Field is not of type " + std::string(#cppType)); \
        return std::get<cppType>(data); \
    }


#define ADD_TRANSFORM_FUNCTION(argType, cppType, enumType, FunctionSuffix) \
    ConfigField& Transform##FunctionSuffix(std::function<ConfigFieldDataType(argType)> transform) \
    { \
        if (type != enumType) \
            throw ConfigError("Field is not of type " + std::string(#cppType)); \
        data = transform(std::get<cppType>(data)); \
        return *this; \
    }

#define ADD_CHECK_FUNCTION(argType, cppType, enumType, FunctionSuffix) \
    ConfigField& Check##FunctionSuffix(std::function<std::string(argType)> check) \
    { \
        if (type != enumType) \
            throw ConfigError("Field is not of type " + std::string(#cppType)); \
        try \
        { \
            std::string res; \
            if (!(res = check(std::get<cppType>(data))).empty()) \
                throw ConfigError("Check failed for table field: " + res); \
        } \
        catch (CoreException&) { throw; } \
        catch (std::exception& e) { throw CoreException("Check failed for table field: " + std::string(e.what())); } \
        catch (...) { throw CoreException("Check failed for table field"); } \
        return *this; \
    }
#define ADD_CHECK_FUNCTION_CONST(argType, cppType, enumType, FunctionSuffix) \
    const ConfigField& Check##FunctionSuffix(std::function<std::string(argType)> check) const \
    { \
        return Check##FunctionSuffix(check); \
    }

#define ADD_GET_VALUE_FUNCTION(argType, cppType, enumType, FunctionSuffix) \
    cppType GetAs##FunctionSuffix() \
    { \
        if (type != enumType) \
            throw ConfigError("Field is not of type " + std::string(#cppType)); \
        try \
        { \
            return std::get<cppType>(data); \
        } \
        catch (CoreException&) { throw; } \
        catch (std::exception& e) { throw CoreException("Check failed for table field: " + std::string(e.what())); } \
        catch (...) { throw CoreException("Check failed for table field"); } \
    }

#define ADD_GET_VALUE_FUNCTION_CONST(argType, cppType, enumType, FunctionSuffix) \
    cppType GetAs##FunctionSuffix() const \
    { \
        if (type != enumType) \
            throw ConfigError("Field is not of type " + std::string(#cppType)); \
        try \
        { \
            return std::get<cppType>(data); \
        } \
        catch (CoreException&) { throw; } \
        catch (std::exception& e) { throw CoreException("Check failed for table field: " + std::string(e.what())); } \
        catch (...) { throw CoreException("Check failed for table field"); } \
    }

#define ADD_TYPE_FUNCTIONS(argType, cppType, enumType, FunctionSuffix) \
    ADD_CONVERTION_OPERATOR(cppType, enumType) \
    ADD_CHECK_FUNCTION(argType, cppType, enumType, FunctionSuffix) \
    ADD_CHECK_FUNCTION_CONST(argType, cppType, enumType, FunctionSuffix) \
    ADD_TRANSFORM_FUNCTION(argType, cppType, enumType, FunctionSuffix) \
    ADD_GET_VALUE_FUNCTION(argType, cppType, enumType, FunctionSuffix) \
    ADD_GET_VALUE_FUNCTION_CONST(argType, cppType, enumType, FunctionSuffix)


namespace OBT
{
    using ConfigFieldDataType = std::variant<bool, int, float, std::string, ConfigTable>;
    class ConfigField
    {
    public:
        ConfigField(const ConfigFieldDataType& data);
        ConfigField(const ConfigField& other) { Copy(other); }
        const ConfigField& operator=(const ConfigField& other) { Copy(other); return *this; }

        ADD_TYPE_FUNCTIONS(bool, bool, ConfigFieldType::BOOL, Bool)
        ADD_TYPE_FUNCTIONS(int, int, ConfigFieldType::INT, Int)
        ADD_TYPE_FUNCTIONS(float, float, ConfigFieldType::FLOAT, Float)
        ADD_TYPE_FUNCTIONS(const std::string&, std::string, ConfigFieldType::STRING, String)
        ADD_TYPE_FUNCTIONS(const ConfigTable&, ConfigTable, ConfigFieldType::TABLE, Table)

        operator ConfigFieldDataType() const { return data; }

        const ConfigField& Check(std::function<std::string(ConfigFieldDataType)> check) const
        {
            try 
            { 
                std::string res;
                if (!(res = check(data)).empty()) 
                    throw ConfigError("Check failed for table field: " + res);
            } 
            catch (const CoreException&) { throw; }
            catch (std::exception& e) { throw CoreException("Check failed for table field: " + std::string(e.what())); }
            catch (...) { throw CoreException("Check failed for table field"); }

            return *this;
        }
        

        ConfigField& Transform(std::function<ConfigFieldDataType(const ConfigFieldDataType&)> transform) \
        {
            data = transform(data);
            return *this;
        }
        
        ConfigField& Each(std::function<void(const std::string& fieldName, ConfigField& fieldValue)> callback)
        {
            if (type != ConfigFieldType::TABLE)
                throw ConfigError("Field is not of type table");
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
             case ConfigFieldType::TABLE:
                // os << std::get<ConfigTable>(field.data);
                os << "<table>";
                break;
            default:
                throw CoreException("Unknown field type");
            }
            return os;
        }

        ConfigField* Clone() const;
    protected: 
        void Copy(const ConfigField& other);

    private:
        ConfigFieldDataType data;
        ConfigFieldType type;
    };
}

#undef ADD_CHECK_FUNCTION
#undef ADD_TRANSFORM_FUNCTION
#undef ADD_CONVERTION_OPERATOR
#undef ADD_TYPE_FUNCTIONS