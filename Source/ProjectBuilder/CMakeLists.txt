add_library(ProjectBuilder STATIC Private/ProjectBuildManager.cpp)

target_include_directories(ProjectBuilder
    PUBLIC Public
    PRIVATE Private
)

target_link_libraries(ProjectBuilder PUBLIC Core BuildCore ConfigCore)