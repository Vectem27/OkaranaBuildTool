#include "ProjectLuaModuleCompiler.hpp"
#include <iostream>

using namespace OBT;

void ProjectLuaModuleCompiler::CompileModule(const ModuleCompilationInfo& info)
{
    std::cout << "Start module compilation : " << info.output << std::endl;
}
