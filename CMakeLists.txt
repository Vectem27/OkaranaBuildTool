cmake_minimum_required(VERSION 3.20)


set(MAJOR_VERSION 1)
set(MINOR_VERSION 0)
set(PATCH_VERSION 0)


project(OkaranaBuildTool
    VERSION ${MAJOR_VERSION}.${MINOR_VERSION}.${PATCH_VERSION}
    LANGUAGES C CXX
)

add_compile_definitions(OBT_MAJOR_VERSION=${MAJOR_VERSION})
add_compile_definitions(OBT_MINOR_VERSION=${MINOR_VERSION})
add_compile_definitions(OBT_PATCH_VERSION=${PATCH_VERSION})

option(ENABLE_COMMANDS_PRINT "Display commands executed by Okarana Build Tool" OFF)
if (ENABLE_COMMANDS_PRINT)
    add_compile_definitions(ENABLE_COMMANDS_PRINT)
endif()

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(OBT_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/Bin" CACHE PATH "OBT output directory")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${OBT_OUTPUT_DIRECTORY}/$<CONFIG>")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${OBT_OUTPUT_DIRECTORY}/$<CONFIG>")

add_subdirectory(ThirdParty/lua-5.4.8)
add_subdirectory(Source)

# OS
# Architecture
if(CMAKE_SIZEOF_VOID_P EQUAL 8)
    target_compile_definitions(OkaranaBuildTool PRIVATE ARCH_64)
else()
    target_compile_definitions(OkaranaBuildTool PRIVATE ARCH_32)
endif()

set(LIBS_DIR ${CMAKE_SOURCE_DIR}/ThirdParty)

# Cli11 (Include only)

set(CLI11_DIR ${LIBS_DIR}/CLI11/)
set(CLI11_INC_DIR ${CLI11_DIR})
target_include_directories(OkaranaBuildTool SYSTEM PRIVATE ${CLI11_INC_DIR})

option(BUILD_TESTING "Build OBT unit tests" OFF)
if(BUILD_TESTING)
    include(CTest)
    add_subdirectory(Tests)
endif()