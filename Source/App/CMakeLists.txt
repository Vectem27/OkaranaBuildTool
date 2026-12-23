add_library(App STATIC Private/App.cpp Private/AppUnitCompiler.cpp)


target_include_directories(App
    PRIVATE Private
    PUBLIC Public
)
 
target_link_libraries(App PUBLIC Core PRIVATE ConfigCore LuaConfig BuildCore CompilerCore ProjectBuilder ProjectCompiler LuaToolchain)