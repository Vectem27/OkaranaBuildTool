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
        virtual void AddField(const std::string& fieldName, const ConfigField& field) = 0;

    };
};