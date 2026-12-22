add_library(LuaConfig STATIC 
    Private/LuaConfigReader.cpp
    Private/LuaConfigReaderFactory.cpp
)

set(LIBS_DIR ${CMAKE_SOURCE_DIR}/ThirdParty)
set(LUA_DIR ${LIBS_DIR}/lua-5.4.8)

# Sol2 (Include only)
set(SOL2_DIR ${LIBS_DIR}/sol2/)
set(SOL2_INC_DIR ${SOL2_DIR}/include)

target_include_directories(LuaConfig 
    PUBLIC Public
    PRIVATE Private
)
target_include_directories(LuaConfig SYSTEM PUBLIC ${SOL2_INC_DIR})
target_include_directories(LuaConfig SYSTEM PUBLIC ${LUA_DIR}/src)

target_link_libraries(LuaConfig PUBLIC ConfigCore)

target_link_libraries(LuaConfig PRIVATE lua)