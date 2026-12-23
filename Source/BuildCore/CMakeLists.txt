add_library(BuildCore STATIC 
    Private/IBuildConfigManager.cpp
    Private/ModuleDependencyHelper.cpp
)

target_include_directories(BuildCore
    PUBLIC Public
    PRIVATE Private
)

target_link_libraries(BuildCore PUBLIC Core)