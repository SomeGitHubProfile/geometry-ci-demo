#pragma once

#include <geometry/maths/types/vector3d.hpp>

namespace geometry::maths::functions {
    template<Numeric T>
    [[nodiscard]] constexpr T dot_product(
        const types::Vector2D<T>& first,
        const types::Vector2D<T>& second
    ) noexcept(noexcept(first.x * second.x + first.y * second.y)) {
        return first.x * second.x + first.y * second.y;
    }

    template<Numeric T>
    [[nodiscard]] constexpr T dot_product(
        const types::Vector3D<T>& first,
        const types::Vector3D<T>& second
    ) noexcept(noexcept(first.x * second.x + first.y * second.y + first.z * second.z)) {
        return first.x * second.x + first.y * second.y + first.z * second.z;
    }
}
