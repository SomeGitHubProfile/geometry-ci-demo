add_library(
    geometry_ui_render_backend
    STATIC
    include/geometry/ui/render/backend/globe/perspective.hpp
    include/geometry/ui/render/backend/globe/sphere_mesh.hpp globe/sphere_mesh.cpp
    include/geometry/ui/render/backend/globe/camera_matrices.hpp globe/camera_matrices.cpp
)

add_library(geometry::ui::render::backend ALIAS geometry_ui_render_backend)
target_include_directories(geometry_ui_render_backend PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>)
target_link_libraries(geometry_ui_render_backend PUBLIC geometry::ui::render)
enable_coverage(geometry_ui_render_backend)
