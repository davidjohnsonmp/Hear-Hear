cmake_minimum_required(VERSION 3.22)

# Must be set before project() so it reaches the compiler checks.
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.15" CACHE STRING "Oldest macOS the plug-in supports")

project(HearHear VERSION 1.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# The code every Hiccup Audio plug-in shares: the FFT, WAV files, the typeface and the
# installer script. To work on both at once, configure with
# -DFETCHCONTENT_SOURCE_DIR_HICCUP_CORE=/path/to/hiccup-core.
include(FetchContent)
FetchContent_Declare(hiccup_core
    GIT_REPOSITORY https://github.com/davidjohnsonmp/hiccup-core.git
    GIT_TAG 17e67ee8944d06e19f0ecc149cf62ceef79f1989)
FetchContent_MakeAvailable(hiccup_core)

add_library(hh_engine STATIC
    source/engine/Params.cpp
    source/engine/Granulator.cpp
    source/engine/Effects.cpp
    source/engine/Modulators.cpp
    source/engine/Chamber.cpp
    source/engine/Engine.cpp
    source/engine/Presets.cpp)
target_include_directories(hh_engine PUBLIC source/engine)
target_link_libraries(hh_engine PUBLIC hiccup::core)
if(NOT MSVC)
    target_compile_options(hh_engine PRIVATE -O3 -Wall -Wextra -Wshadow)
endif()

enable_testing()
add_executable(hh_engine_tests tests/engine_tests.cpp)
target_link_libraries(hh_engine_tests PRIVATE hh_engine)
add_test(NAME engine COMMAND hh_engine_tests)

add_executable(hear-hear-render tools/render.cpp)
target_link_libraries(hear-hear-render PRIVATE hh_engine)

option(HH_BUILD_PLUGIN "Build the plug-in (downloads JUCE)" ON)
if(HH_BUILD_PLUGIN)
    add_subdirectory(source/plugin)
endif()
