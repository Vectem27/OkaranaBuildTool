#include "LuaConfigReaderFactory.hpp"
#include "LuaConfigReader.hpp"

using namespace OBT;

IConfigReader* LuaConfigReaderFactory::CreateConfigReader() const
{
    auto reader = new LuaConfigReader(); 
    for (const auto& [fieldName, field] : configFieldsToAddByDefault)
        reader->AddField(fieldName, field);
    return reader;
}

void LuaConfigReaderFactory::AddFieldsToAddByDefault(const std::string& fieldName, const ConfigField& field)
{
    configFieldsToAddByDefault.emplace(fieldName, field);
}

void LuaConfigReaderFactory::RemoveFieldsToAddByDefault(const std::string& fieldName) 
{ 
    configFieldsToAddByDefault.erase(fieldName); 
}
