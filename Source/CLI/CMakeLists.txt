add_executable(OkaranaBuildTool 
    Private/HostEnvironnment.cpp
    Private/BuildCmd.cpp
    Private/BuildCmd2.cpp
    Private/Main.cpp
)

target_include_directories(OkaranaBuildTool
    PRIVATE Private
    PUBLIC Public
)

target_link_libraries(OkaranaBuildTool PRIVATE Core App ConfigCore LuaConfig BuildApp)

if(OBT_LINUX_MUSL)
    if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux")
        message(FATAL_ERROR "OBT_LINUX_MUSL requires a Linux target")
    endif()
    target_compile_definitions(OkaranaBuildTool PRIVATE OBT_LINUX_MUSL)
endif()

add_custom_command(TARGET OkaranaBuildTool POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/Resources"
        "$<TARGET_FILE_DIR:OkaranaBuildTool>/Resources"
    VERBATIM
)