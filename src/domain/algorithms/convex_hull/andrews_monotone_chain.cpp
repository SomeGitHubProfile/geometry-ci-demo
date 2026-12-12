#include <geometry/domain/algorithms/convex_hull.hpp>

#include <algorithm>
#include <cmath>
#include <functional>
#include <ranges>
#include <stdexcept>
#include <vector>

#include <geometry/maths/types/point2d.hpp>
#include <geometry/domain/algorithms/orientation_predicate.hpp>

using geometry::maths::types::Point2D;
using namespace geometry::domain::algorithms;

namespace {
    std::vector<Point2D<>> build_chain(const std::ranges::input_range auto& sorted_points) {
        std::vector<Point2D<>> chain;
        for (const auto& point : sorted_points) {
            while (
                chain.size() >= 2 &&
                orientation_predicate(
                    chain[chain.size() - 2],
                    chain.back(),
                    point
                ) != TurnOrientation::CounterClockwise
            ) {
                chain.pop_back();
            }
            chain.push_back(point);
        }

        chain.pop_back();
        return chain;
    }
}

std::vector<Point2D<>> convex_hull::andrews_monotone_chain(const std::span<const Point2D<>> points) {
    for (const auto& [x, y] : points) {
        if (!std::isfinite(x) || !std::isfinite(y)) {
            throw std::invalid_argument("Point coordinates must be finite");
        }
    }

    auto sorted_points = points | std::ranges::to<std::vector>();
    std::ranges::sort(sorted_points);

    const auto unique_end = std::ranges::unique(sorted_points).begin();
    sorted_points.erase(unique_end, sorted_points.end());

    if (sorted_points.size() < 3) {
        return sorted_points;
    }

    auto lower_chain = build_chain(sorted_points);
    auto upper_chain = build_chain(std::views::reverse(sorted_points));

    lower_chain.insert(
        lower_chain.end(),
        std::make_move_iterator(upper_chain.begin()),
        std::make_move_iterator(upper_chain.end())
    );
    return lower_chain;
}
