cmake_minimum_required(VERSION 3.20)

project(OkaranaBuildTool
    VERSION 0.1.0
    LANGUAGES C CXX
)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/bin)

add_subdirectory(Source)

# OS
if(WIN32)
    target_compile_definitions(OkaranaBuildTool PRIVATE _WIN32)
elseif(UNIX)
    target_compile_definitions(OkaranaBuildTool PRIVATE __linux__)
endif()

# Architecture
if(CMAKE_SIZEOF_VOID_P EQUAL 8)
    target_compile_definitions(OkaranaBuildTool PRIVATE ARCH_64)
else()
    target_compile_definitions(OkaranaBuildTool PRIVATE ARCH_32)
endif()

# Scripts
set(SCRIPT_DIR ${CMAKE_SOURCE_DIR}/Scripts)
if (EXISTS ${SCRIPT_DIR})
    file(COPY ${SCRIPT_DIR}
        DESTINATION ${CMAKE_RUNTIME_OUTPUT_DIRECTORY})
endif()


# Lua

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

target_link_libraries(OkaranaBuildTool PRIVATE ${LUA_LIB})
target_include_directories(OkaranaBuildTool SYSTEM PRIVATE ${LUA_DIR}/src)


# Sol2 (Include only)

set(SOL2_DIR ${LIBS_DIR}/sol2/)
set(SOL2_INC_DIR ${SOL2_DIR}/include)
target_include_directories(OkaranaBuildTool SYSTEM PRIVATE ${SOL2_INC_DIR})


# Cli11 (Include only)

set(CLI11_DIR ${LIBS_DIR}/CLI11/)
set(CLI11_INC_DIR ${CLI11_DIR})
target_include_directories(OkaranaBuildTool SYSTEM PRIVATE ${CLI11_INC_DIR})