#pragma once

#include "ConfigField.hpp"
#include "ConfigTable.hpp"
#include "ConfigTypes.hpp"
#include "IConfigReader.hpp"

#include <cstdlib>
#include <sol/sol.hpp>
#include <sol/table.hpp>

#include <charconv>

namespace OBT
{
    template<typename T>
    concept LuaIndexable = requires(T t)
    {
        t["key"];
    };

    class LuaConfigReader : public IConfigReader
    {
    public:
        LuaConfigReader();
        virtual ~LuaConfigReader();

        virtual void Read(std::filesystem::path filePath) override;
        virtual ConfigField& GetField(const std::string& fieldName) override;
        virtual void AddField(const std::string& fieldName, const ConfigField& field) override;
        
    protected:
        ConfigField& SetField(const std::string& fieldName, const ConfigField& field);

        template<LuaIndexable T>
        ConfigField BuildField(const std::string& fieldName, T& luaObject) const;

        template<LuaIndexable T>
        void InjectField(T& luaObject, const std::string& fieldName, const ConfigField& field) const;

    private:
        sol::state * lua;

        std::unordered_map<std::string, ConfigField> fields;
    };


    static bool IsLuaInteger(const std::string& value)
    {
        if (value.empty())
            return false;

        int result;
        const auto [ptr, ec] = std::from_chars(
            value.data(),
            value.data() + value.size(),
            result);

        return ec == std::errc{} && ptr == value.data() + value.size();
    }

    template<LuaIndexable T>
    ConfigField LuaConfigReader::BuildField(const std::string& fieldName, T& luaObject) const
    {
        sol::object field;
        if (IsLuaInteger(fieldName))

            
            field = luaObject[std::strtol(fieldName.c_str(), nullptr, 10)];
        else
            field = luaObject[fieldName.c_str()];
        if (!field.valid())
            throw ConfigError("Field not found: " + fieldName);


        if (field.get_type() == sol::type::number)
        {
            //if (field.is<int>())
            //{
            //    int number = field.as<int>();
            //    return ConfigField(number);
            //}

            double number = field.as<double>();
            return ConfigField((float)number);
        }
        else if (field.get_type() == sol::type::string)
        {
            std::string str = field.as<std::string>();
            return ConfigField(str);
        }
        else if (field.get_type() == sol::type::boolean)
        {
            bool boolean = field.as<bool>();
            return ConfigField(boolean);
        }
        else if (field.get_type() == sol::type::table)
        {
            ConfigTable confTable;

            sol::table table = field;
            
            for(const auto& [fieldName, value] : table)
            {
                std::string stringKey;

                switch (fieldName.get_type())
                {
                    case sol::type::string:
                        stringKey = fieldName.as<std::string>();
                        break;

                    case sol::type::number:
                        stringKey = std::to_string(fieldName.as<int>());
                        break;

                    case sol::type::boolean:
                        stringKey = fieldName.as<bool>() ? "true" : "false";
                        break;

                    default:
                        continue;
                }

                confTable.Add(stringKey, BuildField(stringKey, table));
            }

            return ConfigField(confTable);
        }

        throw ConfigError("Unsupported field type for field: " + fieldName);
    }

    template<LuaIndexable T>
    void LuaConfigReader::InjectField(T& luaObject, const std::string& fieldName, const ConfigField& field) const
    {
        switch (field.GetType())
        {
        case ConfigFieldType::BOOL:
            luaObject[fieldName] = static_cast<bool>(field);
            return;
        case ConfigFieldType::INT:
            luaObject[fieldName] = static_cast<int>(field);
            return;
        case ConfigFieldType::FLOAT:
            luaObject[fieldName] = static_cast<double>(field);
            return;
        case ConfigFieldType::STRING:
            luaObject[fieldName] = static_cast<std::string>(field);
            return;
        case ConfigFieldType::TABLE:
            sol::table table = lua->create_table();
            static_cast<ConfigTable>(field).Each([this, &table](const std::string & fieldName, const ConfigField & field) {
                InjectField(table, fieldName, field);
            });
            luaObject[fieldName] = table; 
            return;
        }

        throw ConfigError("Unsupported field type for field: " + fieldName);
    }
}

