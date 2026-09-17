add_library(CompilerCore STATIC
    "Public/CompilationTypes.hpp"
)

target_include_directories(CompilerCore
    PUBLIC Public
    PRIVATE Private
)

target_link_libraries(CompilerCore PUBLIC Core BuildCore ConfigCore)