#pragma once

#include <cmath>

#include <geometry/shared_utils/concepts/binary_result.hpp>
#include <geometry/shared_utils/concepts/numeric.hpp>
#include <geometry/shared_utils/concepts/numeric_transformations.hpp>

using namespace geometry::shared_utils;

namespace geometry::maths::types {
    template<Numeric T = double>
    struct Vector2D final {
        T x{}, y{};

        constexpr Vector2D() noexcept(std::is_nothrow_default_constructible_v<T>) = default;
        constexpr Vector2D(const Vector2D& rhs) noexcept(std::is_nothrow_copy_constructible_v<T>) = default;
        constexpr Vector2D(Vector2D&& rhs) noexcept(std::is_nothrow_move_constructible_v<T>) = default;
        constexpr Vector2D& operator=(const Vector2D&) noexcept(std::is_nothrow_copy_assignable_v<T>) = default;
        constexpr Vector2D& operator=(Vector2D&&) noexcept(std::is_nothrow_move_assignable_v<T>) = default;
        constexpr auto operator<=>(const Vector2D&) const = default;

        template<NumericUniformInitializableFromUniversalRef<T> U, NumericUniformInitializableFromUniversalRef<T> V>
        constexpr explicit(AnyNumericUniversalRefExplicitlyConvertibleTo<T, U, V>) Vector2D(U&& x, V&& y) noexcept(
            std::is_nothrow_constructible_v<T, U> && std::is_nothrow_constructible_v<T, V>
        ) : x{std::forward<U>(x)}, y{std::forward<V>(y)} {}

        template <NumericUniformInitializableFromCLref<T> U> requires (!std::same_as<T, U>)
        constexpr explicit(NumericCLrefExplicitlyConvertibleTo<U, T>) Vector2D(const Vector2D<U>& rhs) noexcept(
            std::is_nothrow_constructible_v<T, const U&>
        ) : x{rhs.x}, y{rhs.y} {}

        template <NumericUniformInitializableFrom<T> U> requires (!std::same_as<T, U>)
        constexpr explicit(NumericExplicitlyConvertibleTo<U, T>) Vector2D(Vector2D<U>&& rhs) noexcept(
            std::is_nothrow_constructible_v<T, U>
        ) : x{std::move(rhs.x)}, y{std::move(rhs.y)} {}

        constexpr Vector2D<decltype(+x)> operator+() const noexcept(noexcept(Vector2D<decltype(+x)>{+x, +y})) {
            return Vector2D<decltype(+x)>{+x, +y};
        }

        constexpr Vector2D<decltype(-x)> operator-() const noexcept(noexcept(Vector2D<decltype(-x)>{-x, -y})) {
            return Vector2D<decltype(-x)>{-x, -y};
        }

        template<Numeric U> requires requires { std::declval<T&>() += std::declval<const U&>(); }
        constexpr Vector2D& operator+=(const Vector2D<U>& rhs) noexcept(noexcept(x += rhs.x)) {
            x += rhs.x;
            y += rhs.y;
            return *this;
        }

        template<Numeric U> requires requires { std::declval<T&>() -= std::declval<const U&>(); }
        constexpr Vector2D& operator-=(const Vector2D<U>& rhs) noexcept(noexcept(x -= rhs.x)) {
            x -= rhs.x;
            y -= rhs.y;
            return *this;
        }

        template<Numeric Scalar> requires requires { std::declval<T&>() *= std::declval<const Scalar&>(); }
        constexpr Vector2D& operator*=(const Scalar scalar) noexcept(noexcept(x *= scalar)) {
            x *= scalar;
            y *= scalar;
            return *this;
        }

        template<Numeric Scalar> requires requires { std::declval<T&>() /= std::declval<const Scalar&>(); }
        constexpr Vector2D& operator/=(const Scalar scalar) noexcept(noexcept(x /= scalar)) {
            x /= scalar;
            y /= scalar;
            return *this;
        }

        constexpr T squared_norm() const noexcept(noexcept(x * x + y * y)) {
            return x * x + y * y;
        }

        constexpr T norm() const noexcept(noexcept(std::sqrt(squared_norm()))) requires requires { std::sqrt(this->squared_norm()); } {
            return std::sqrt(squared_norm());
        }

        constexpr void normalize() requires requires { *this /= this->norm(); } {
            *this /= norm();
        }

        constexpr Vector2D normalized() const requires requires(Vector2D vector) { vector.normalize(); } {
            auto vector = *this;
            vector.normalize();
            return vector;
        }
    };

    template<Numeric U, Numeric V> requires requires { std::declval<const U&>() + std::declval<const V&>(); }
    constexpr Vector2D<AdditionResultOf<const U&, const V&>> operator+(const Vector2D<U>& lhs, const Vector2D<V>& rhs) noexcept(
        noexcept(Vector2D<AdditionResultOf<const U&, const V&>>{lhs.x + rhs.x, lhs.y + rhs.y})
    ) {
        return Vector2D<AdditionResultOf<const U&, const V&>>{lhs.x + rhs.x, lhs.y + rhs.y};
    }

    template<Numeric U, Numeric V> requires requires { std::declval<const U&>() - std::declval<const V&>(); }
    constexpr Vector2D<SubtractionResultOf<const U&, const V&>> operator-(const Vector2D<U>& lhs, const Vector2D<V>& rhs) noexcept(
        noexcept(Vector2D<SubtractionResultOf<const U&, const V&>>{lhs.x - rhs.x, lhs.y - rhs.y})
    ) {
        return Vector2D<SubtractionResultOf<const U&, const V&>>{lhs.x - rhs.x, lhs.y - rhs.y};
    }

    template<Numeric V, Numeric S> requires requires { std::declval<const V&>() * std::declval<const S&>(); }
    constexpr Vector2D<MultiplicationResultOf<const V&, const S&>> operator*(const Vector2D<V>& vector, const S& scalar) noexcept(
        noexcept(Vector2D<MultiplicationResultOf<const V&, const S&>>{vector.x * scalar, vector.y * scalar})
    ) {
        return Vector2D<MultiplicationResultOf<const V&, const S&>>{vector.x * scalar, vector.y * scalar};
    }

    template<Numeric S, Numeric V> requires requires { std::declval<const S&>() * std::declval<const V&>(); }
    constexpr Vector2D<MultiplicationResultOf<const S&, const V&>> operator*(const S& scalar, const Vector2D<V>& vector) noexcept(
        noexcept(Vector2D<MultiplicationResultOf<const S&, const V&>>{scalar * vector.x, scalar * vector.y})
    ) {
        return Vector2D<MultiplicationResultOf<const S&, const V&>>{scalar * vector.x, scalar * vector.y};
    }

    template<Numeric V, Numeric S> requires requires { std::declval<const V&>() / std::declval<const S&>(); }
    constexpr Vector2D<DivisionResultOf<const V&, const S&>> operator/(const Vector2D<V>& vector, const S& scalar) noexcept(
        noexcept(Vector2D<DivisionResultOf<const V&, const S&>>{vector.x / scalar, vector.y / scalar})
    ) {
        return Vector2D<DivisionResultOf<const V&, const S&>>{vector.x / scalar, vector.y / scalar};
    }
}
