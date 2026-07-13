#pragma once

class ConfigTable;

namespace OBT
{
    namespace Checker
    {
        inline bool IsBool(bool) { return true; }
        inline bool IsInt(int) { return true; }
        inline bool IsFloat(float) { return true; }
        inline bool IsTable(const ConfigTable&) { return true; }
    }
}