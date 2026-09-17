add_library(ProjectCompiler STATIC 
    "Private/ProjectLuaModuleCompiler.cpp"
)

target_include_directories(ProjectCompiler
    PUBLIC Public
    PRIVATE Private
)

target_link_libraries(ProjectCompiler PUBLIC Core ConfigCore CompilerCore)