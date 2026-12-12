#include <geometry/application/orientation_predicate/compute_orientation_predicate.hpp>

#include <geometry/domain/algorithms/orientation_predicate.hpp>

using geometry::maths::types::Point2D;

geometry::domain::algorithms::TurnOrientation geometry::application::ComputeOrientationPredicate::execute(
    const Point2D<>& begin,
    const Point2D<>& end,
    const Point2D<>& target
) const {
    return domain::algorithms::orientation_predicate(begin, end, target);
}
