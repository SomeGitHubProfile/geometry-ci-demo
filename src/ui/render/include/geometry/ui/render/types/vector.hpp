#pragma once

#include <array>
#include <cmath>

namespace geometry::ui::render::types {
    template<std::floating_point T>
    using Vec3 = std::array<T, 3>;

    using Vec3f = Vec3<float>;
    using Vec3d = Vec3<double>;

    template<std::floating_point T>
    [[nodiscard]] constexpr Vec3<T> sum_vec3(const Vec3<T>& lhs, const Vec3<T>& rhs) noexcept {
        return {
            lhs[0] + rhs[0],
            lhs[1] + rhs[1],
            lhs[2] + rhs[2]
        };
    }

    template<std::floating_point T>
    [[nodiscard]] constexpr Vec3<T> sub_vec3(const Vec3<T>& lhs, const Vec3<T>& rhs) noexcept {
        return {
            lhs[0] - rhs[0],
            lhs[1] - rhs[1],
            lhs[2] - rhs[2]
        };
    }

    template<std::floating_point T>
    [[nodiscard]] constexpr Vec3<T> neg_vec3(const Vec3<T>& vector) noexcept {
        return {
            -vector[0],
            -vector[1],
            -vector[2]
        };
    }

    template<std::floating_point T>
    [[nodiscard]] constexpr Vec3<T> scale_vec3(const Vec3<T>& vector, const float scale) noexcept {
        return {
            vector[0] * scale,
            vector[1] * scale,
            vector[2] * scale
        };
    }

    template<std::floating_point T>
    [[nodiscard]] constexpr T dot_vec3(const Vec3<T>& lhs, const Vec3<T>& rhs) noexcept {
        return lhs[0] * rhs[0] + lhs[1] * rhs[1] + lhs[2] * rhs[2];
    }

    template<std::floating_point T>
    [[nodiscard]] constexpr Vec3<T> cross_vec3(const Vec3<T>& lhs, const Vec3<T>& rhs) noexcept {
        return {
            lhs[1] * rhs[2] - lhs[2] * rhs[1],
            lhs[2] * rhs[0] - lhs[0] * rhs[2],
            lhs[0] * rhs[1] - lhs[1] * rhs[0]
        };
    }


    template<std::floating_point T>
    [[nodiscard]] constexpr T squared_norm_vec3(const Vec3<T>& vector) noexcept {
        return dot_vec3(vector, vector);
    }

    template<std::floating_point T>
    [[nodiscard]] constexpr T norm_vec3(const Vec3<T>& vector) noexcept {
        return std::sqrt(squared_norm_vec3(vector));
    }

    template<std::floating_point T>
    constexpr void normalize_vec3(Vec3<T>& vector, float tolerance = 0) noexcept {
        const auto norm = norm_vec3(vector);
        if (norm <= tolerance) {
            return;
        }
        const auto inverse_norm = 1 / norm;
        vector[0] *= inverse_norm;
        vector[1] *= inverse_norm;
        vector[2] *= inverse_norm;
    }

    template<std::floating_point T>
    [[nodiscard]] constexpr Vec3<T> normalized_vec3(const Vec3<T>& vector, float tolerance = 0) noexcept {
        auto copy = vector;
        normalize_vec3(copy, tolerance);
        return copy;
    }
}
