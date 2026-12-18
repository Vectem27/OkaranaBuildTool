add_library(ProjectCompiler STATIC 
    "Private/ProjectLuaModuleCompiler.cpp"
    "Private/Process.cpp"
    "Private/ProjectLuaUnitLinker.cpp"
    "Private/ProjectLuaCompilationOptimizer.cpp"
    "Private/CompileCommandManager.cpp"
    "Private/LuaToolchainSelector.cpp"
)


target_include_directories(ProjectCompiler
    PUBLIC Public
    PRIVATE Private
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
set(SOL2_DIR ${LIBS_DIR}/sol2)
set(SOL2_INC_DIR ${SOL2_DIR}/include)

# Crypto
set(CRYPTO_DIR ${LIBS_DIR}/Crypto)

# Json
set(JSON_DIR ${LIBS_DIR}/nlohmann_json)

target_include_directories(ProjectCompiler SYSTEM PUBLIC ${SOL2_INC_DIR})
target_include_directories(ProjectCompiler SYSTEM PUBLIC ${LUA_DIR}/src)
target_include_directories(ProjectCompiler SYSTEM PUBLIC ${CRYPTO_DIR})
target_include_directories(ProjectCompiler SYSTEM PUBLIC ${JSON_DIR})

target_link_libraries(ProjectCompiler PRIVATE ${LUA_LIB})

target_link_libraries(ProjectCompiler PUBLIC Core  ConfigCore CompilerCore)