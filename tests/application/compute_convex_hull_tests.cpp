#include <catch2/catch_test_macros.hpp>

#include <geometry/application/convex_hull/compute_convex_hull.hpp>

#include <limits>
#include <stdexcept>
#include <vector>

using geometry::maths::types::Point2D;
using geometry::application::ComputeConvexHull;

TEST_CASE("ComputeConvexHull returns convex hull") {
    const ComputeConvexHull use_case;

    const std::vector<Point2D<>> points{
        {0.0, 0.0},
        {0.0, 1.0},
        {0.25, 0.25},
        {1.0, 0.0}
    };

    const std::vector<Point2D<>> expected{
        {0.0, 0.0},
        {1.0, 0.0},
        {0.0, 1.0}
    };

    REQUIRE(use_case.execute(points) == expected);
}

TEST_CASE("ComputeConvexHull propagates invalid input") {
    const ComputeConvexHull use_case;

    const std::vector<Point2D<>> points{
        {0.0, 0.0},
        {
            std::numeric_limits<double>::quiet_NaN(),
            1.0
        }
    };

    REQUIRE_THROWS_AS(
        use_case.execute(points),
        std::invalid_argument
    );
}
