#include "ConfigTable.hpp"

#include "ConfigTypes.hpp"
#include "ConfigField.hpp"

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



ConfigTable& ConfigTable::Each(std::function<void(const std::string&, const ConfigField&)> callback)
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
