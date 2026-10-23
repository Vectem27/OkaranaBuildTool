#pragma once 

#include "IConfigReaderFactory.hpp"
#include <unordered_map>
#include <string>
#include "ConfigField.hpp"

namespace OBT
{
    class LuaConfigReaderFactory : public IConfigReaderFactory
    {
    public:
        virtual IConfigReader* CreateConfigReader() const override;

        void AddFieldsToAddByDefault(const std::string& fieldName, const ConfigField& field);
        void RemoveFieldsToAddByDefault(const std::string& fieldName);
    private:
        std::unordered_map<std::string, ConfigField> configFieldsToAddByDefault;
    };
}