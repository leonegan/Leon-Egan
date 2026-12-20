cmake_minimum_required(VERSION 3.24)
project(KeyDrop VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

option(KEYDROP_BUILD_TESTS "Build unit tests" ON)
option(KEYDROP_BUILD_PLUGIN "Build the JUCE plugin" OFF)

# Newer CMake (4.x) rejects old minimum versions in fetched dependencies.
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
include(FetchContent)
FetchContent_Declare(signalsmith-stretch
    GIT_REPOSITORY https://github.com/Signalsmith-Audio/signalsmith-stretch.git
    GIT_TAG 1.4.0
    GIT_SHALLOW ON)
FetchContent_MakeAvailable(signalsmith-stretch)

add_subdirectory(core)

if(KEYDROP_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

if(KEYDROP_BUILD_PLUGIN)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.4
        GIT_SHALLOW ON)
    FetchContent_MakeAvailable(JUCE)
    add_subdirectory(plugin)
endif()
