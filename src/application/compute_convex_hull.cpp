#include <geometry/application/convex_hull/compute_convex_hull.hpp>

#include <span>

#include <geometry/domain/algorithms/convex_hull.hpp>

using geometry::maths::types::Point2D;

std::vector<Point2D<>> geometry::application::ComputeConvexHull::execute(const std::span<const Point2D<>> points) const {
    return domain::algorithms::convex_hull::andrews_monotone_chain(points);
}
