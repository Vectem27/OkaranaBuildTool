add_library(Core STATIC
    Private/FileHelper.cpp
    Private/StringHelper.cpp
    Private/MetaFileHelper.cpp
)

target_include_directories(Core
    PUBLIC
        Public

    PRIVATE
        Private
)


# Crypto
set(CRYPTO_DIR ${LIBS_DIR}/Crypto)
target_include_directories(Core SYSTEM PRIVATE ${CRYPTO_DIR})