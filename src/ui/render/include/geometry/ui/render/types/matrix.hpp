#pragma once

#include <array>
#include <cstdint>

namespace geometry::ui::render::types {
    template<std::floating_point T, std::uint32_t N>
    using SquareMat = std::array<T, N * N>;

    template<std::floating_point T>
    using Mat3 = SquareMat<T, 3>;

    using Mat3f = Mat3<float>;
    using Mat3d = Mat3<double>;

    template<std::floating_point T>
    using Mat4 = SquareMat<T, 4>;

    using Mat4f = Mat4<float>;
    using Mat4d = Mat4<double>;

    template<std::floating_point T, std::uint32_t N>
    [[nodiscard]] SquareMat<T, N> mul_square_mat(const SquareMat<T, N>& lhs, const SquareMat<T, N>& rhs) noexcept {
        SquareMat<T, N> result{};
        for (std::uint32_t row = 0; row < N; ++row) {
            for (std::uint32_t i = 0; i < N; ++i) {
                const auto lhs_value = lhs[row * N + i];
                for (std::uint32_t column = 0; column < N; ++column) {
                    result[row * N + column] += lhs_value * rhs[i * N + column];
                }
            }
        }
        return result;
    }

    template<std::floating_point T>
    [[nodiscard]] Mat4<T> mul_mat4(const Mat4<T>& lhs, const Mat4<T>& rhs) noexcept {
        return mul_square_mat<T, 4>(lhs, rhs);
    }
}
