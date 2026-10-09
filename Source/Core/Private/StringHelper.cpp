#include "StringHelper.hpp"

std::string OBT::ResolveStringVariable(const std::string& str, const std::string& varName, const std::string& varValue)
{
    std::string realVarName = "{" + varName + "}";
    if (str.empty())
        return str;

    std::string res = str;
    size_t pos = 0;

    while ((pos = res.find(realVarName, pos)) != std::string::npos)
    {
        res.replace(pos, realVarName.length(), varValue);
        pos += varValue.length();
    }

    return res;
}