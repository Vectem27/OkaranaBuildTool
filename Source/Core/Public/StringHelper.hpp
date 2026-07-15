#pragma once

#include <string>

namespace OBT
{
    /**
    * @brief Resolve a string by replacing variable like {VarName} to its value
    * 
    * @param str The string to resolve
    * @param varName The variable name to replace
    * @param varValue The variable value to replace with
    * @return std::string The resolved string
    */
    std::string ResolveStringVariable(const std::string& str, const std::string& varName, const std::string& varValue);
}