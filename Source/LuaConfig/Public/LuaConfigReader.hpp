#pragma once

#include "ConfigField.hpp"
#include "ConfigTable.hpp"
#include "ConfigTypes.hpp"
#include "IConfigReader.hpp"

#include <sol/sol.hpp>
#include <sol/table.hpp>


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

    protected:
        ConfigField& SetField(const std::string& fieldName, const ConfigField& field);

        template<LuaIndexable T>
        ConfigField BuildField(const std::string& fieldName, T& luaObject) const;

    private:
        sol::state * lua;

        std::unordered_map<std::string, ConfigField> fields;
    };


    template<LuaIndexable T>
    ConfigField LuaConfigReader::BuildField(const std::string& fieldName, T& luaObject) const
    {
        auto field = luaObject[fieldName.c_str()];
        if (!field.valid())
            throw ConfigError("Field not found: " + fieldName);


        if (field.get_type() == sol::type::number)
        {
            double number = field;

            return ConfigField((float)number);
        }
        else if (field.get_type() == sol::type::string)
        {
            std::string str = field;
            return ConfigField(str);
        }
        else if (field.get_type() == sol::type::boolean)
        {
            bool boolean = field;
            return ConfigField(boolean);
        }
        else if (field.get_type() == sol::type::table)
        {
            ConfigTable confTable;

            sol::table table = field;
            
            for(const auto& [fieldName, value] : table)
            {
                std::cout << "Field name: " << fieldName.as<std::string>() << std::endl;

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
}

