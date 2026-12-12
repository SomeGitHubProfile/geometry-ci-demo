add_executable(
    geometry_presentation_tests
    convex_hull_presenter_tests.cpp
)

target_link_libraries(
    geometry_presentation_tests
    PRIVATE
    Catch2::Catch2WithMain
    geometry::presentation
)

catch_discover_tests(geometry_presentation_tests)
enable_coverage(geometry_presentation_tests)
