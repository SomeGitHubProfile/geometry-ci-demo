add_library(
    geometry_application
    STATIC
    include/geometry/application/orientation_predicate/orientation_predicate_use_case.hpp
    include/geometry/application/orientation_predicate/compute_orientation_predicate.hpp
    compute_orientation_predicate.cpp

    include/geometry/application/convex_hull/convex_hull_use_case.hpp
    include/geometry/application/convex_hull/compute_convex_hull.hpp
    compute_convex_hull.cpp

    include/geometry/application/globe/camera.hpp
    include/geometry/application/globe/globe_use_case.hpp
    include/geometry/application/globe/globe_world.hpp
    globe_world.cpp
)

add_library(geometry::application ALIAS geometry_application)
target_include_directories(geometry_application PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>)
target_link_libraries(geometry_application PUBLIC geometry::domain)
enable_coverage(geometry_application)
