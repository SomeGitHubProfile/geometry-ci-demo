#pragma once

#include <geometry/maths/types/point2d.hpp>
#include <geometry/maths/types/vector2d.hpp>

namespace geometry::maths::functions {
    template<Numeric T>
    [[nodiscard]] constexpr T cross_product_2d(
        const types::Vector2D<T>& first,
        const types::Vector2D<T>& second
    ) noexcept(noexcept(first.x * second.y - first.y * second.x)) {
        return first.x * second.y - first.y * second.x;
    }

    template<Numeric T>
    [[nodiscard]] constexpr T cross_product_2d(
        const types::Point2D<T>& origin,
        const types::Point2D<T>& first,
        const types::Point2D<T>& second
    ) noexcept(noexcept(cross_product_2d(first - origin, second - origin))) {
        return cross_product_2d(first - origin, second - origin);
    }
}
