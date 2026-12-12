#pragma once

#include <geometry/application/orientation_predicate/orientation_predicate_use_case.hpp>

namespace geometry::application {
    class ComputeOrientationPredicate final : public OrientationPredicateUseCase {
    public:
        [[nodiscard]] domain::algorithms::TurnOrientation execute(
            const maths::types::Point2D<>& begin,
            const maths::types::Point2D<>& end,
            const maths::types::Point2D<>& target
        ) const override;
    };
}
