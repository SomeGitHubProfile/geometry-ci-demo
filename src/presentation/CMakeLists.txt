add_library(
    geometry_presentation
    STATIC
    include/geometry/presentation/orientation_predicate/orientation_predicate_view.hpp
    include/geometry/presentation/orientation_predicate/orientation_predicate_presenter.hpp
    orientation_predicate_presenter.cpp

    include/geometry/presentation/convex_hull/convex_hull_view.hpp
    include/geometry/presentation/convex_hull/convex_hull_presenter.hpp
    convex_hull_presenter.cpp

    include/geometry/presentation/globe/globe_detail_settings.hpp
    include/geometry/presentation/globe/globe_state.hpp
    include/geometry/presentation/globe/globe_view_model.hpp
    include/geometry/presentation/globe/globe_view.hpp
    include/geometry/presentation/globe/globe_presenter.hpp globe_presenter.cpp
)

add_library(geometry::presentation ALIAS geometry_presentation)
target_include_directories(geometry_presentation PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>)
target_link_libraries(geometry_presentation PUBLIC geometry::application)
enable_coverage(geometry_presentation)
