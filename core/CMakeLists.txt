cmake_minimum_required(VERSION 3.21)
project(RLUPKCore LANGUAGES C CXX)

# Reading and decrypting packages, without Qt, so that other tools can use it as well
add_library(RLUPKCore STATIC
    Aes256.cpp
    Aes256.hpp
    miniz.c
    miniz.h
    UpkPackage.cpp
    UpkPackage.hpp
)
target_include_directories(RLUPKCore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_features(RLUPKCore PUBLIC cxx_std_17)
target_compile_definitions(RLUPKCore PRIVATE
    MINIZ_NO_ARCHIVE_APIS
    MINIZ_NO_STDIO
    MINIZ_NO_TIME
    MINIZ_NO_ZLIB_COMPATIBLE_NAMES
)
