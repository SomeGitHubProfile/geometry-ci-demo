#include <catch2/catch_test_macros.hpp>

#include <geometry/domain/algorithms/convex_hull.hpp>

#include <limits>
#include <stdexcept>
#include <vector>

using geometry::maths::types::Point2D;
using geometry::domain::algorithms::convex_hull::andrews_monotone_chain;

TEST_CASE ("Convex hull of an empty range is empty") {
    constexpr std::vector<Point2D<>> points{};

    REQUIRE(andrews_monotone_chain(points).empty());
}

TEST_CASE ("Convex hull of one point contains that point") {
    std::vector<Point2D<>> points{{1.0, 2.0}};

#ifdef WIN32
    points.push_back({2.0, 3.0});
#endif

    const std::vector<Point2D<>> expected{{1.0, 2.0}};

    REQUIRE(andrews_monotone_chain(points) == expected);
}

TEST_CASE ("Convex hull removes duplicate points") {
    const std::vector<Point2D<>> points{
        {0.0, 0.0},
        {1.0, 0.0},
        {0.0, 0.0},
        {0.0, 1.0},
        {1.0, 0.0}
    };

    const std::vector<Point2D<>> expected{
        {0.0, 0.0},
        {1.0, 0.0},
        {0.0, 1.0}
    };

    REQUIRE(andrews_monotone_chain(points) == expected);
}

TEST_CASE ("Convex hull excludes points inside a square") {
    const std::vector<Point2D<>> points{
        {0.0, 0.0},
        {0.0, 1.0},
        {0.3, 0.7},
        {1.0, 0.0},
        {0.5, 0.5},
        {1.0, 1.0}
    };

    const std::vector<Point2D<>> expected{
        {0.0, 0.0},
        {1.0, 0.0},
        {1.0, 1.0},
        {0.0, 1.0}
    };

    REQUIRE(andrews_monotone_chain(points) == expected);
}

TEST_CASE ("Convex hull of collinear points contains only endpoints") {
    const std::vector<Point2D<>> points{
        {0.0, 0.0},
        {-1.0, -1.0},
        {2.0, 2.0},
        {1.5, 1.5}
    };

    const std::vector<Point2D<>> expected{
        {-1.0, -1.0},
        {2.0, 2.0}
    };

    REQUIRE(andrews_monotone_chain(points) == expected);
}

TEST_CASE ("Convex hull does not modify the input") {
    const std::vector<Point2D<>> points{
        {1.0, 1.0},
        {0.0, 0.0},
        {0.5, 0.5}
    };
    const auto original_points = points;

    auto _ = andrews_monotone_chain(points);

    REQUIRE(points == original_points);
}

TEST_CASE ("Convex hull rejects non-finite coordinates") {
    const auto quiet_nan = std::numeric_limits<double>::quiet_NaN();
    const auto signaling_nan = std::numeric_limits<double>::signaling_NaN();
    const auto infinity = std::numeric_limits<double>::infinity();

    SECTION("Quiet NaN") {
        const std::vector<Point2D<>> points{
            {0.0, 0.0},
            {quiet_nan, 1.0}
        };

        REQUIRE_THROWS_AS(andrews_monotone_chain(points), std::invalid_argument);
    }

    SECTION("Signaling NaN") {
        const std::vector<Point2D<>> points{
            {0.0, 0.0},
            {signaling_nan, 1.0}
        };

        REQUIRE_THROWS_AS(andrews_monotone_chain(points), std::invalid_argument);
    }

    SECTION("Positive infinity") {
        const std::vector<Point2D<>> points{
            {0.0, 0.0},
            {infinity, 1.0}
        };

        REQUIRE_THROWS_AS(andrews_monotone_chain(points), std::invalid_argument);
    }
}
