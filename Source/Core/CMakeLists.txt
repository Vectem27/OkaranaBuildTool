add_library(Core STATIC
    Private/FileHelper.cpp
    Private/StringHelper.cpp
)

target_include_directories(Core
    PUBLIC
        Public

    PRIVATE
        Private
)