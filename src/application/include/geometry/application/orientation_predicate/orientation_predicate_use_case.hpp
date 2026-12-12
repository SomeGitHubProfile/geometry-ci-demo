#pragma once

#include <geometry/maths/types/point2d.hpp>
#include <geometry/domain/algorithms/orientation_predicate.hpp>

namespace geometry::application {
    class OrientationPredicateUseCase {
    public:
        virtual ~OrientationPredicateUseCase() = default;

        [[nodiscard]] virtual domain::algorithms::TurnOrientation execute(
            const maths::types::Point2D<>& begin,
            const maths::types::Point2D<>& end,
            const maths::types::Point2D<>& target
        ) const = 0;
    };
}
