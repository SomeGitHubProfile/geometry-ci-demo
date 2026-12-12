add_executable(
    geometry_domain_tests
    algorithms/convex_hull/andrews_monotone_chain_tests.cpp
)

target_link_libraries(
    geometry_domain_tests
    PRIVATE
    Catch2::Catch2WithMain
    geometry::domain
)

catch_discover_tests(geometry_domain_tests)
enable_coverage(geometry_domain_tests)
