#pragma once

#include <map>
#include <string>
#include <functional>

namespace OBT
{
    class ConfigField;

    class ConfigTable
    {
    public:
        ConfigTable() = default;
        ConfigTable(const ConfigTable& other) { Copy(other); }
        const ConfigTable& operator=(const ConfigTable& other) { Copy(other); return *this; }

        struct Iterator
        {
            std::string string;
            const std::map<std::string, ConfigField*>& fields;

            Iterator& operator++();
            bool operator!=(const Iterator& other) const { return string != other.string; }

            std::tuple<std::string, const ConfigField&> operator*() const;
        };

        Iterator begin()
        {
            if (fields.empty())
                return end();
            return {fields.begin()->first, fields};
        }

        Iterator end() { return {"", fields}; }

        ConfigTable& Each(std::function<void(const std::string&, ConfigField&)> callback);
        const ConfigTable& Each(std::function<void(const std::string&, const ConfigField&)> callback) const;

        ConfigField& Add(const std::string& fieldName, const ConfigField& field);

        ConfigTable* Clone() const;

        const bool HasField(const std::string& fieldName) const { return fields.find(fieldName) != fields.end(); }

        const ConfigField& GetField(const std::string& fieldName) const;
        ConfigField& GetField(const std::string& fieldName);

        ConfigField& operator[](const std::string& fieldName) { return GetField(fieldName); }
        const ConfigField& operator[](const std::string& fieldName) const { return GetField(fieldName); }
    protected: 
        void Copy(const ConfigTable& other);

    protected:
        std::map<std::string, ConfigField*> fields;
    };
}