add_library(BuildCore STATIC Private/IBuildConfigManager.cpp)

target_include_directories(BuildCore
    PUBLIC Public
    PRIVATE Private
)

target_link_libraries(BuildCore PUBLIC Core)