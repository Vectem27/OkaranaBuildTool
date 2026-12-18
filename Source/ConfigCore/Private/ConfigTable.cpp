#include "ConfigTable.hpp"

#include "ConfigTypes.hpp"
#include "ConfigField.hpp"
#include "CoreException.hpp"

using namespace OBT;

ConfigTable::Iterator& ConfigTable::Iterator::operator++()
{
    auto it = fields.find(string);
    if (it != fields.end())
    {
        ++it;
        if (it != fields.end())
            string = it->first;
        else
            string.clear();
    }

    return *this;
}

std::tuple<std::string, const ConfigField&> ConfigTable::Iterator::operator*() const
{
    auto it = fields.find(string);
    if (it != fields.end())
        return {it->first, *(it->second)};
    else
        throw OBT::OutOfBoundException("Iterator out of bounds");
}



ConfigTable& ConfigTable::Each(std::function<void(const std::string&, ConfigField&)> callback)
{
    for (const auto& [key, value] : fields)
        callback(key, *value);
    return *this;
}

const ConfigTable& ConfigTable::Each(std::function<void(const std::string&, const ConfigField&)> callback) const
{
    for (const auto& [key, value] : fields)
        callback(key, *value);
    return *this;
}

ConfigField& ConfigTable::Add(const std::string& fieldName, const ConfigField& field)
{
    fields[fieldName] = field.Clone();
    return *fields[fieldName];
}

const ConfigField& ConfigTable::GetField(const std::string& fieldName) const
{
    auto it = fields.find(fieldName);
    if (it != fields.end())
        return *it->second;
    else
        throw OBT::CoreException("Field not found: " + fieldName);
}

ConfigField& ConfigTable::GetField(const std::string& fieldName)
{
    auto it = fields.find(fieldName);
    if (it != fields.end())
        return *it->second;
    else
        throw OBT::CoreException("Field not found: " + fieldName);
}


ConfigTable* ConfigTable::Clone() const
{
    return new ConfigTable(*this);
}

void ConfigTable::Copy(const ConfigTable& other)
{  
    if (this == &other)
        return;

    for(const auto& [fieldName, field] : other.fields)
        Add(fieldName, *field);
}
