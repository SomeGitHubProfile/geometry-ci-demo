add_executable(
    geometry_application_tests
    compute_convex_hull_tests.cpp
)

target_link_libraries(
    geometry_application_tests
    PRIVATE
    Catch2::Catch2WithMain
    geometry::application
)

catch_discover_tests(geometry_application_tests)
enable_coverage(geometry_application_tests)
