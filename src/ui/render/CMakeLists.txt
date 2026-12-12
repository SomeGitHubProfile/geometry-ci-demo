add_library(geometry_ui_render INTERFACE)
add_library(geometry::ui::render ALIAS geometry_ui_render)
set_target_properties(geometry_ui_render PROPERTIES LINKER_LANGUAGE CXX)
target_include_directories(geometry_ui_render INTERFACE $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>)

add_subdirectory(backend)

add_subdirectory(opengl)
get_target_property(opengl_target geometry::ui::render::opengl ALIASED_TARGET)
add_library(geometry::ui::render::implementation ALIAS "${opengl_target}")
