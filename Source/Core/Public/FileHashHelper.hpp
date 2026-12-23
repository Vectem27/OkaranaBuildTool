#pragma once

#include <filesystem>
#include <string>

namespace OBT
{
    std::string ComputeFileHash(const std::filesystem::path& filePath);
}