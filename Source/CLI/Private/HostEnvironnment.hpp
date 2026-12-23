#pragma once

#include <string>

namespace HostEnvironment
{
    std::string GetSystem();
    std::string GetCpuArchitecture();
    std::string GetAbi();
}