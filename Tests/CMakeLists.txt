find_package(Catch2 3 QUIET)
if(NOT Catch2_FOUND)
    include(FetchContent)
    if(POLICY CMP0135)
        cmake_policy(SET CMP0135 NEW)
    endif()
    FetchContent_Declare(
        Catch2
        URL https://github.com/catchorg/Catch2/archive/refs/tags/v3.8.1.tar.gz
        URL_HASH SHA256=18b3f70ac80fccc340d8c6ff0f339b2ae64944782f8d2fca2bd705cf47cadb79
    )
    FetchContent_MakeAvailable(Catch2)
endif()

add_executable(OBTTests BuildGraphTests.cpp)
target_include_directories(OBTTests PRIVATE ${PROJECT_SOURCE_DIR}/Source/Planner/Public)
target_link_libraries(OBTTests PRIVATE Catch2::Catch2WithMain)

include(Catch)
catch_discover_tests(OBTTests)
