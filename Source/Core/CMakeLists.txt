add_library(Core STATIC
    Private/FileHashHelper.cpp
    Private/FileHelper.cpp
    Private/StringHelper.cpp
    Private/MetaFileHelper.cpp
)


# Crypto
set(LIBS_DIR ${CMAKE_SOURCE_DIR}/ThirdParty)
set(CRYPTO_DIR ${LIBS_DIR}/Crypto)

target_include_directories(Core
    PUBLIC
        Public

    PRIVATE
        Private
        ${CRYPTO_DIR}
)
