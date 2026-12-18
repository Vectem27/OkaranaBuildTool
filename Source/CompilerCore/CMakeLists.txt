add_library(CompilerCore INTERFACE
)

target_include_directories(CompilerCore
    INTERFACE Public
)

target_link_libraries(CompilerCore INTERFACE Core BuildCore ConfigCore)