qt_add_executable(geometry main.cpp)

set_target_properties(
    geometry
    PROPERTIES
    WIN32_EXECUTABLE ON
    MACOSX_BUNDLE ON
)

target_link_libraries(
    geometry
    PRIVATE
    geometry::ui
    geometry::ui::render::implementation
)

if(CMAKE_BUILD_TYPE STREQUAL "Debug" AND WIN32)
    set_target_properties(${PROJECT_NAME} PROPERTIES WIN32_EXECUTABLE FALSE)

    # Force -mconsole linker flag on MinGW to override Qt's -mwindows
    if(MINGW)
        target_link_options(${PROJECT_NAME} PRIVATE -mconsole)
    endif()
endif()

dev_deploy_runtime_qt_executable(geometry)
enable_coverage(geometry)
