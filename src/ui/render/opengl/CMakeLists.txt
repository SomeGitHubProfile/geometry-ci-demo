qt_add_library(
    geometry_ui_render_opengl
    STATIC
    configure_render.cpp

    include/geometry/ui/render/opengl/utils/check_size.hpp
    include/geometry/ui/render/opengl/utils/build_shader_program.hpp utils/build_shader_program.cpp

    include/geometry/ui/render/opengl/globe/shaders/surface_vertex_shader.hpp
    include/geometry/ui/render/opengl/globe/shaders/surface_fragment_shader.hpp
    include/geometry/ui/render/opengl/globe/shaders/grid_vertex_shader.hpp
    include/geometry/ui/render/opengl/globe/shaders/grid_fragment_shader.hpp

    include/geometry/ui/render/opengl/globe/passes/surface_pass.hpp globe/passes/surface_pass.cpp
    include/geometry/ui/render/opengl/globe/passes/grid_pass.hpp globe/passes/grid_pass.cpp

    include/geometry/ui/render/opengl/globe/globe_renderer.hpp globe/globe_renderer.cpp
    include/geometry/ui/render/opengl/globe/globe_widget.hpp globe/globe_widget.cpp
)

add_library(geometry::ui::render::opengl ALIAS geometry_ui_render_opengl)
target_include_directories(geometry_ui_render_opengl PRIVATE $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>)
target_link_libraries(
    geometry_ui_render_opengl
    PRIVATE
    geometry::ui::render::backend
    Qt6::OpenGLWidgets
    Qt6::OpenGL
)
enable_coverage(geometry_ui_render_opengl)
