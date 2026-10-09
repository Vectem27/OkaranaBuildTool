#pragma once 

#include "IConfigReaderFactory.hpp"

namespace OBT
{
    class LuaConfigReaderFactory : public IConfigReaderFactory
    {
    public:
        virtual IConfigReader* CreateConfigReader() const override;
    };
}