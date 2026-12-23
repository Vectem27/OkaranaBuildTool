add_library(LuaToolchain STATIC
    "Private/LuaToolchainSelector.cpp"
)

target_include_directories(LuaToolchain
    PUBLIC Public
    PRIVATE Private
)

set(LIBS_DIR ${CMAKE_SOURCE_DIR}/ThirdParty)
set(LUA_DIR ${LIBS_DIR}/lua-5.4.8)

# Sol2 (Include only)
set(SOL2_DIR ${LIBS_DIR}/sol2)
set(SOL2_INC_DIR ${SOL2_DIR}/include)

target_include_directories(LuaToolchain SYSTEM PRIVATE ${SOL2_INC_DIR})
target_include_directories(LuaToolchain SYSTEM PRIVATE ${LUA_DIR}/src)

target_link_libraries(LuaToolchain PRIVATE lua)
target_link_libraries(LuaToolchain PUBLIC Core  ConfigCore)