#pragma once

#include <span>
#include <vector>

#include <geometry/maths/types/point2d.hpp>

namespace geometry::domain::algorithms::convex_hull {
    [[nodiscard]] std::vector<maths::types::Point2D<>> andrews_monotone_chain(std::span<const maths::types::Point2D<>> points);
}
