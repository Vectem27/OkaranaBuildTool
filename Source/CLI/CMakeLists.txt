add_executable(OkaranaBuildTool 
    Private/BuildCmd.cpp
    Private/Main.cpp
)

target_include_directories(OkaranaBuildTool
    PRIVATE Private
    PUBLIC Public
)

target_link_libraries(OkaranaBuildTool PRIVATE Core App ConfigCore LuaConfig)