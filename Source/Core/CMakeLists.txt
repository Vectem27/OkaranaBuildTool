add_library(Core STATIC
    Private/FileHelper.cpp
)

target_include_directories(Core
    PUBLIC
        Public

    PRIVATE
        Private
)