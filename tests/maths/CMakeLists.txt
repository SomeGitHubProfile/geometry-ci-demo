add_executable(
    geometry_maths_tests
)

target_link_libraries(
    geometry_maths_tests
    PRIVATE
    Catch2::Catch2WithMain
    geometry::maths
)

catch_discover_tests(geometry_maths_tests)
