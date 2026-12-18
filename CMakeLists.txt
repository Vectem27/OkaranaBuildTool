cmake_minimum_required(VERSION 3.20)


set(MAJOR_VERSION 0)
set(MINOR_VERSION 4)
set(PATCH_VERSION 0)


project(OkaranaBuildTool
    VERSION ${MAJOR_VERSION}.${MINOR_VERSION}.${PATCH_VERSION}
    LANGUAGES C CXX
)

add_compile_definitions(OBT_MAJOR_VERSION=${MAJOR_VERSION})
add_compile_definitions(OBT_MINOR_VERSION=${MINOR_VERSION})
add_compile_definitions(OBT_PATCH_VERSION=${PATCH_VERSION})

if (ENABLE_COMMANDS_PRINT)
    add_compile_definitions(ENABLE_COMMANDS_PRINT)
endif()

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

set(RESSOURCES_DIR ${CMAKE_SOURCE_DIR}/Resources)
if (EXISTS ${RESSOURCES_DIR})
    if (MSVC)
        file(COPY ${RESSOURCES_DIR}
            DESTINATION ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/Debug)
    else()
        file(COPY ${RESSOURCES_DIR}
            DESTINATION ${CMAKE_RUNTIME_OUTPUT_DIRECTORY})
    endif()
endif()

set(LIBS_DIR ${CMAKE_SOURCE_DIR}/ThirdParty)

# Cli11 (Include only)

set(CLI11_DIR ${LIBS_DIR}/CLI11/)
set(CLI11_INC_DIR ${CLI11_DIR})
target_include_directories(OkaranaBuildTool SYSTEM PRIVATE ${CLI11_INC_DIR})