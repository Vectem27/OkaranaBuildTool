#pragma once


namespace OBT
{
    class IConfigReader;


    class IConfigReaderFactory
    {
    public:
        virtual ~IConfigReaderFactory() = default;

        virtual IConfigReader* CreateConfigReader() const = 0;
    };
}

