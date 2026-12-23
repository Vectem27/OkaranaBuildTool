add_library(BuildApp STATIC Private/BuildApp.cpp)


target_include_directories(BuildApp
    PRIVATE Private
    PUBLIC Public
)
 
target_link_libraries(BuildApp 
    PUBLIC 
        Core 
    PRIVATE 
        ConfigCore
        LuaConfig
        BuildCore
        CompilerCore
        ProjectBuilder
        ProjectCompiler
        Planner
)