#pragma once

#include <geometry/maths/types/point3d.hpp>

using geometry::maths::types::Vector3D;
using geometry::maths::types::Point3D;

namespace geometry::domain::types {
    template<std::floating_point T = double>
    struct Ray3D {
        Point3D<T> origin{};
        Vector3D<T> direction{};

        static constexpr Ray3D normalized(const Point3D<T>& origin, const Vector3D<T>& direction) noexcept {
            return {
                .origin = origin,
                .direction = direction.normalized()
            };
        }

        constexpr Point3D<T> at(T t) const noexcept {
            return origin + direction * t;
        }
    };
}
