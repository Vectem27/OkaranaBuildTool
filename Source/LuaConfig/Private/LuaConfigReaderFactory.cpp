#include "LuaConfigReaderFactory.hpp"
#include "LuaConfigReader.hpp"

using namespace OBT;

IConfigReader* LuaConfigReaderFactory::CreateConfigReader() const
{
    return new LuaConfigReader();
}