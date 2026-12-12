#pragma once

#include <cmath>

#include <geometry/maths/types/vector2d.hpp>

using namespace geometry::shared_utils;

namespace geometry::maths::types {
    template<Numeric T = double>
    struct Vector3D final {
        T x{}, y{}, z{};

        constexpr Vector3D() noexcept(std::is_nothrow_default_constructible_v<T>) = default;
        constexpr Vector3D(const Vector3D& rhs) noexcept(std::is_nothrow_copy_constructible_v<T>) = default;
        constexpr Vector3D(Vector3D&& rhs) noexcept(std::is_nothrow_move_constructible_v<T>) = default;
        constexpr Vector3D& operator=(const Vector3D&) noexcept(std::is_nothrow_copy_assignable_v<T>) = default;
        constexpr Vector3D& operator=(Vector3D&&) noexcept(std::is_nothrow_move_assignable_v<T>) = default;
        constexpr auto operator<=>(const Vector3D&) const = default;

        template<
            NumericUniformInitializableFromUniversalRef<T> U,
            NumericUniformInitializableFromUniversalRef<T> V,
            NumericUniformInitializableFromUniversalRef<T> W
        > constexpr explicit(AnyNumericUniversalRefExplicitlyConvertibleTo<T, U, V, W>) Vector3D(U&& x, V&& y, W&& z) noexcept(
            std::is_nothrow_constructible_v<T, U> && std::is_nothrow_constructible_v<T, V> && std::is_nothrow_constructible_v<T, W>
        ) : x{std::forward<U>(x)}, y{std::forward<V>(y)}, z{std::forward<W>(z)} {}

        template <NumericUniformInitializableFromCLref<T> U> requires (!std::same_as<T, U>)
        constexpr explicit(NumericCLrefExplicitlyConvertibleTo<U, T>) Vector3D(const Vector3D<U>& rhs) noexcept(
            std::is_nothrow_constructible_v<T, const U&>
        ) : x{rhs.x}, y{rhs.y}, z{rhs.z} {}

        template <NumericUniformInitializableFromCLref<T> U>
        constexpr explicit Vector3D(const Vector2D<U>& rhs) noexcept(
            std::is_nothrow_constructible_v<T, const U&>
        ) : x{rhs.x}, y{rhs.y} {}

        template <NumericUniformInitializableFrom<T> U> requires (!std::same_as<T, U>)
        constexpr explicit(NumericExplicitlyConvertibleTo<U, T>) Vector3D(Vector3D<U>&& rhs) noexcept(
            std::is_nothrow_constructible_v<T, U>
        ) : x{std::move(rhs.x)}, y{std::move(rhs.y)}, z{std::move(rhs.z)} {}

        template <NumericUniformInitializableFrom<T> U>
        constexpr explicit Vector3D(Vector2D<U>&& rhs) noexcept(
            std::is_nothrow_constructible_v<T, U>
        ) : x{std::move(rhs.x)}, y{std::move(rhs.y)} {}

        constexpr Vector3D<decltype(+x)> operator+() const noexcept(noexcept(Vector3D<decltype(+x)>{+x, +y})) {
            return Vector3D<decltype(+x)>{+x, +y, +z};
        }

        constexpr Vector3D<decltype(-x)> operator-() const noexcept(noexcept(Vector3D<decltype(-x)>{-x, -y})) {
            return Vector3D<decltype(-x)>{-x, -y, -z};
        }

        template<Numeric U> requires requires { std::declval<T&>() += std::declval<const U&>(); }
        constexpr Vector3D& operator+=(const Vector3D<U>& rhs) noexcept(noexcept(x += rhs.x)) {
            x += rhs.x;
            y += rhs.y;
            z += rhs.z;
            return *this;
        }

        template<Numeric U> requires requires { std::declval<T&>() -= std::declval<const U&>(); }
        constexpr Vector3D& operator-=(const Vector3D<U>& rhs) noexcept(noexcept(x -= rhs.x)) {
            x -= rhs.x;
            y -= rhs.y;
            z -= rhs.z;
            return *this;
        }

        template<Numeric Scalar> requires requires { std::declval<T&>() *= std::declval<const Scalar&>(); }
        constexpr Vector3D& operator*=(const Scalar scalar) noexcept(noexcept(x *= scalar)) {
            x *= scalar;
            y *= scalar;
            z *= scalar;
            return *this;
        }

        template<Numeric Scalar> requires requires { std::declval<T&>() /= std::declval<const Scalar&>(); }
        constexpr Vector3D& operator/=(const Scalar scalar) noexcept(noexcept(x /= scalar)) {
            x /= scalar;
            y /= scalar;
            z /= scalar;
            return *this;
        }

        constexpr Vector2D<T> xy() const noexcept(noexcept(Vector2D{x, y})) {
            return Vector2D{x, y};
        }

        constexpr Vector2D<T> xz() const noexcept(noexcept(Vector2D{x, z})) {
            return Vector2D{x, z};
        }

        constexpr Vector2D<T> yz() const noexcept(noexcept(Vector2D{y, z})) {
            return Vector2D{y, z};
        }

        constexpr T squared_norm() const noexcept(noexcept(x * x + y * y + z * z)) {
            return x * x + y * y + z * z;
        }

        constexpr T norm() const noexcept(noexcept(std::sqrt(squared_norm()))) requires requires { std::sqrt(this->squared_norm()); } {
            return std::sqrt(squared_norm());
        }

        constexpr void normalize() requires requires { *this /= this->norm(); } {
            *this /= norm();
        }

        constexpr Vector3D normalized() const requires requires(Vector3D vector) { vector.normalize(); } {
            auto vector = *this;
            vector.normalize();
            return vector;
        }
    };

    template<Numeric U, Numeric V> requires requires { std::declval<const U&>() + std::declval<const V&>(); }
    constexpr Vector3D<AdditionResultOf<const U&, const V&>> operator+(const Vector3D<U>& lhs, const Vector3D<V>& rhs) noexcept(
        noexcept(Vector3D<AdditionResultOf<const U&, const V&>>{lhs.x + rhs.x, lhs.y + rhs.y, lhs.z + rhs.z})
    ) {
        return Vector3D<AdditionResultOf<const U&, const V&>>{lhs.x + rhs.x, lhs.y + rhs.y, lhs.z + rhs.z};
    }

    template<Numeric U, Numeric V> requires requires { std::declval<const U&>() - std::declval<const V&>(); }
    constexpr Vector3D<SubtractionResultOf<const U&, const V&>> operator-(const Vector3D<U>& lhs, const Vector3D<V>& rhs) noexcept(
        noexcept(Vector3D<SubtractionResultOf<const U&, const V&>>{lhs.x - rhs.x, lhs.y - rhs.y, lhs.z - rhs.z})
    ) {
        return Vector3D<SubtractionResultOf<const U&, const V&>>{lhs.x - rhs.x, lhs.y - rhs.y, lhs.z - rhs.z};
    }

    template<Numeric V, Numeric S> requires requires { std::declval<const V&>() * std::declval<const S&>(); }
    constexpr Vector3D<MultiplicationResultOf<const V&, const S&>> operator*(const Vector3D<V>& vector, const S& scalar) noexcept(
        noexcept(Vector3D<MultiplicationResultOf<const V&, const S&>>{vector.x * scalar, vector.y * scalar, vector.z * scalar})
    ) {
        return Vector3D<MultiplicationResultOf<const V&, const S&>>{vector.x * scalar, vector.y * scalar, vector.z * scalar};
    }

    template<Numeric S, Numeric V> requires requires { std::declval<const S&>() * std::declval<const V&>(); }
    constexpr Vector3D<MultiplicationResultOf<const S&, const V&>> operator*(const S& scalar, const Vector3D<V>& vector) noexcept(
        noexcept(Vector3D<MultiplicationResultOf<const S&, const V&>>{scalar * vector.x, scalar * vector.y, scalar * vector.z})
    ) {
        return Vector3D<MultiplicationResultOf<const S&, const V&>>{scalar * vector.x, scalar * vector.y, scalar * vector.z};
    }

    template<Numeric V, Numeric S> requires requires { std::declval<const V&>() / std::declval<const S&>(); }
    constexpr Vector3D<DivisionResultOf<const V&, const S&>> operator/(const Vector3D<V>& vector, const S& scalar) noexcept(
        noexcept(Vector3D<DivisionResultOf<const V&, const S&>>{vector.x / scalar, vector.y / scalar, vector.z / scalar})
    ) {
        return Vector3D<DivisionResultOf<const V&, const S&>>{vector.x / scalar, vector.y / scalar, vector.z / scalar};
    }
}
