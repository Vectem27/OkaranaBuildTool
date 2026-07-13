add_library(ConfigCore STATIC 
    Private/ConfigField.cpp
    Private/ConfigTable.cpp
)

target_include_directories(ConfigCore 
    PUBLIC Public
    PRIVATE Private
)

target_link_libraries(ConfigCore 
    PUBLIC Core
)