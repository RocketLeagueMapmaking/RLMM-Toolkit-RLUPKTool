cmake_minimum_required(VERSION 3.21)
project(RLUPKTool LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# For PluginManifest.hpp. The release workflow sets it to the tag.
set(PLUGIN_VERSION "0.0.0-dev" CACHE STRING "Version of the plugin")

add_subdirectory(core)

set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)

add_library(RLUPKTool MODULE
    include/Decryptor.hpp
    include/icons.hpp
    include/KeyParser.hpp
    include/PackageCategories.hpp
    include/PluginManifest.hpp
    include/PluginSettings.hpp
    include/RLMMInterface.hpp
    include/RLUPKTool.hpp
    include/RLUPKToolWidget.hpp
    src/Decryptor.cpp
    src/icons.cpp
    src/KeyParser.cpp
    src/PackageCategories.cpp
    src/RLUPKTool.cpp
    src/RLUPKToolWidget.cpp
)
target_include_directories(RLUPKTool PRIVATE include)
target_compile_definitions(RLUPKTool PRIVATE PLUGIN_VERSION="${PLUGIN_VERSION}")
target_link_libraries(RLUPKTool PRIVATE RLUPKCore Qt6::Core Qt6::Gui Qt6::Widgets)

install(TARGETS RLUPKTool DESTINATION .)
install(FILES LICENSES.txt DESTINATION .)
