#include "ConfigField.hpp"

using namespace OBT;

ConfigField::ConfigField(const std::variant<bool, int, float, std::string, ConfigTable>& data)
    : data(data)
{
    if (std::holds_alternative<bool>(data))
        type = ConfigFieldType::BOOL;
    else if (std::holds_alternative<int>(data))
        type = ConfigFieldType::INT;
    else if (std::holds_alternative<float>(data))
        type = ConfigFieldType::FLOAT;
    else if (std::holds_alternative<std::string>(data))
        type = ConfigFieldType::STRING;
    else if (std::holds_alternative<ConfigTable>(data))
        type = ConfigFieldType::TABLE;
    else
        throw ConfigException("Unknown field type");
}

void ConfigField::Copy(const ConfigField& other)
{
    if (this == &other)
        return;

    data = other.data;
}

ConfigField* ConfigField::Clone() const
{
    return new ConfigField(*this);
}
