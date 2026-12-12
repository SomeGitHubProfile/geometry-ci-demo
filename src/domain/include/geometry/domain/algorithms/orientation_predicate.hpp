#pragma once

#include <geometry/shared_utils/concepts/numeric.hpp>
#include <geometry/maths/types/point2d.hpp>
#include <geometry/maths/functions/cross_product_2d.hpp>

namespace geometry::domain::algorithms::detail::orientation_predicate {
    constexpr double default_floating_point_tolerance = 1e-12;
}

using geometry::domain::algorithms::detail::orientation_predicate::default_floating_point_tolerance;

namespace geometry::domain::algorithms {
    enum class TurnOrientation : int {
        Clockwise = -1,
        Collinear = 0,
        CounterClockwise = 1
    };

    template<Numeric T>
    [[nodiscard]] constexpr TurnOrientation orientation_predicate(
        const maths::types::Point2D<T>& begin,
        const maths::types::Point2D<T>& end,
        const maths::types::Point2D<T>& target,
        const T& tolerance
    ) noexcept(
        noexcept(begin.x - end.x) && noexcept(begin.x * end.x) && noexcept(begin.x < end.x)
    ) {
        const auto cross = maths::functions::cross_product_2d(begin, end, target);
        const T zero{};

        if (cross > zero + tolerance) {
            return TurnOrientation::CounterClockwise;
        }
        if (cross < zero - tolerance) {
            return TurnOrientation::Clockwise;
        }
        return TurnOrientation::Collinear;
    }

    template<Numeric T> requires std::floating_point<T>
    [[nodiscard]] constexpr TurnOrientation orientation_predicate(
        const maths::types::Point2D<T>& begin,
        const maths::types::Point2D<T>& end,
        const maths::types::Point2D<T>& target
    ) noexcept(
        noexcept(orientation_predicate(begin, end, target, default_floating_point_tolerance))
    ) {
        return orientation_predicate(begin, end, target, default_floating_point_tolerance);
    }

    template<Numeric T> requires (!std::floating_point<T>)
    [[nodiscard]] constexpr TurnOrientation orientation_predicate(
        const maths::types::Point2D<T>& begin,
        const maths::types::Point2D<T>& end,
        const maths::types::Point2D<T>& target
    ) noexcept(
        noexcept(orientation_predicate(begin, end, target, T{}))
    ) {
        return orientation_predicate(begin, end, target, T{});
    }
}
