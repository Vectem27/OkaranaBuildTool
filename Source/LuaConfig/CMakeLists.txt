add_library(LuaConfig STATIC 
    #Private/LuaConfigField.cpp
    #Private/LuaConfigTable.cpp
    Private/LuaConfigReader.cpp
)

set(LIBS_DIR ${CMAKE_SOURCE_DIR}/ThirdParty)
set(LUA_DIR ${LIBS_DIR}/lua-5.4.8)

if(WIN32)
    set(LUA_LIB ${LUA_DIR}/lib/Debug/lua.lib)
    if(NOT EXISTS ${LUA_LIB})
        message(FATAL_ERROR "Lua library not found: ${LUA_LIB}")
    endif()
else()
    set(LUA_LIB ${LUA_DIR}/lib/liblua.a)
    if(NOT EXISTS ${LUA_LIB})
        message(FATAL_ERROR "Lua library not found: ${LUA_LIB}")
    endif()
endif()

# Sol2 (Include only)
set(SOL2_DIR ${LIBS_DIR}/sol2/)
set(SOL2_INC_DIR ${SOL2_DIR}/include)

target_include_directories(LuaConfig 
    PUBLIC Public
    PRIVATE Private
)
target_include_directories(LuaConfig SYSTEM PRIVATE ${SOL2_INC_DIR})
target_include_directories(LuaConfig SYSTEM PRIVATE ${LUA_DIR}/src)

target_link_libraries(LuaConfig PUBLIC ConfigCore)

target_link_libraries(LuaConfig PRIVATE ${LUA_LIB})