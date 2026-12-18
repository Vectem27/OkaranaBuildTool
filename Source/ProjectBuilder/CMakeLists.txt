add_library(ProjectBuilder STATIC 
    Private/ProjectBuildConfigManager.cpp
    Private/ProjectUnitsManager.cpp
    Private/ProjectModuleManager.cpp
    Private/ProjectDependencyScheduler.cpp
    Private/ProjectModuleDependencyHelper.cpp
)

target_include_directories(ProjectBuilder
    PUBLIC Public
    PRIVATE Private
)

target_link_libraries(ProjectBuilder PUBLIC Core BuildCore ConfigCore)