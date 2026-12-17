add_subdirectory(render)

qt_add_library(
    geometry_ui
    STATIC
    include/geometry/ui/utils/named_widget.hpp
    include/geometry/ui/utils/coordinate_plane_canvas.hpp utils/coordinate_plane_canvas.cpp
    include/geometry/ui/configure_render.hpp configure_render.cpp

    include/geometry/ui/orientation_predicate_widget/orientation_predicate_canvas.hpp
    orientation_predicate_canvas.cpp

    include/geometry/ui/convex_hull_widget/convex_hull_widget_descriptors.hpp
    include/geometry/ui/convex_hull_widget/convex_hull_widget.hpp convex_hull_widget.cpp

    include/geometry/ui/globe_widget/globe_widget_descriptors.hpp
    include/geometry/ui/globe_widget/globe_widget.hpp globe_widget.cpp

    include/geometry/ui/main_window.hpp main_window.cpp
)

add_library(geometry::ui ALIAS geometry_ui)
target_include_directories(geometry_ui PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>)
target_link_libraries(
    geometry_ui
    PUBLIC
    geometry::presentation
    Qt6::Widgets
    PRIVATE
    geometry::ui::render
)
enable_coverage(geometry_ui)
