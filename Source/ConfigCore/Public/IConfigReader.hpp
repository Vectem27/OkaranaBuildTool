#pragma once

#include <filesystem>
#include "ConfigField.hpp"

namespace OBT
{
    class IConfigReader
    {
    public:
        virtual ~IConfigReader() = default;
        virtual void Read(std::filesystem::path filePath) = 0;
        virtual ConfigField& GetField(const std::string& fieldName) = 0;
    };
};