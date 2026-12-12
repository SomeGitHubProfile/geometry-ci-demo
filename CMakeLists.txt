cmake_minimum_required(VERSION 4.3)
list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

project(
    geometry
    VERSION 0.1.0
    LANGUAGES CXX
)

# Project-wide defaults for C++ compilation
set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON) # Generate compile_commands.json for tooling such as clang-tidy

include(FetchContent)
include(CTest)
include(options)
include(build)
include(coverage)

# Architecture layers
add_subdirectory(src/shared_utils)
add_subdirectory(src/maths)
add_subdirectory(src/domain)
add_subdirectory(src/application)
add_subdirectory(src/presentation)

if(QT_UI_ENABLED) # Qt UI required if we build executable application
    find_package(Qt6 6.8 REQUIRED COMPONENTS Widgets OpenGL OpenGLWidgets)
    qt_standard_project_setup()

    add_subdirectory(src/ui)
    add_subdirectory(src/app)
endif()

# Tests go after Qt UI, because tests/ui uses Qt
if(BUILD_TESTING)
    FetchContent_Declare(
        Catch2
        URL https://github.com/catchorg/Catch2/archive/refs/tags/v3.16.1.tar.gz
        URL_HASH SHA256=D16BD1B8B2364918BD472CB216394ACB93BDE6784890DF0D91BCCFB3F28D777D
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
    FetchContent_MakeAvailable(Catch2)

    add_subdirectory(tests)
endif()
