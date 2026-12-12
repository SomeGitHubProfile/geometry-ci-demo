#pragma once

#include <geometry/shared_utils/concepts/binary_result.hpp>
#include <geometry/shared_utils/concepts/numeric.hpp>
#include <geometry/maths/types/vector2d.hpp>

using namespace  geometry::shared_utils;

namespace geometry::maths::types {
    template<Numeric T = double>
    struct Point2D final {
        T x{}, y{};

        constexpr Point2D() noexcept(std::is_nothrow_default_constructible_v<T>) = default;
        constexpr Point2D(const Point2D& rhs) noexcept(std::is_nothrow_copy_constructible_v<T>) = default;
        constexpr Point2D(Point2D&& rhs) noexcept(std::is_nothrow_move_constructible_v<T>) = default;
        constexpr Point2D& operator=(const Point2D&) noexcept(std::is_nothrow_copy_assignable_v<T>) = default;
        constexpr Point2D& operator=(Point2D&&) noexcept(std::is_nothrow_move_assignable_v<T>) = default;
        constexpr auto operator<=>(const Point2D&) const = default;

        template<NumericUniformInitializableFromUniversalRef<T> U, NumericUniformInitializableFromUniversalRef<T> V>
        constexpr explicit(AnyNumericUniversalRefExplicitlyConvertibleTo<T, U, V>) Point2D(U&& x, V&& y) noexcept(
            std::is_nothrow_constructible_v<T, U> && std::is_nothrow_constructible_v<T, V>
        ) : x{std::forward<U>(x)}, y{std::forward<V>(y)} {}

        template <NumericUniformInitializableFromCLref<T> U> requires (!std::same_as<T, U>)
        constexpr explicit(NumericCLrefExplicitlyConvertibleTo<U, T>) Point2D(const Point2D<U>& rhs) noexcept(
            std::is_nothrow_constructible_v<T, const U&>
        ) : x{rhs.x}, y{rhs.y} {}

        template <NumericUniformInitializableFromCLref<T> U>
        constexpr explicit(NumericCLrefExplicitlyConvertibleTo<U, T>) Point2D(const Vector2D<U>& rhs) noexcept(
            std::is_nothrow_constructible_v<T, const U&>
        ) : x{rhs.x}, y{rhs.y} {}

        template <NumericUniformInitializableFrom<T> U> requires (!std::same_as<T, U>)
        constexpr explicit(NumericExplicitlyConvertibleTo<U, T>) Point2D(Point2D<U>&& rhs) noexcept(
            std::is_nothrow_constructible_v<T, U>
        ) : x{std::move(rhs.x)}, y{std::move(rhs.y)} {}

        template <NumericUniformInitializableFrom<T> U>
        constexpr explicit(NumericExplicitlyConvertibleTo<U, T>) Point2D(Vector2D<U>&& rhs) noexcept(
            std::is_nothrow_constructible_v<T, U>
        ) : x{std::move(rhs.x)}, y{std::move(rhs.y)} {}

        template<Numeric U> requires requires { std::declval<T&>() += std::declval<const U&>(); }
        constexpr Point2D& operator+=(const Vector2D<U>& rhs) noexcept(noexcept(x += rhs.x)) {
            x += rhs.x;
            y += rhs.y;
            return *this;
        }

        template<Numeric U> requires requires { std::declval<T&>() -= std::declval<const U&>(); }
        constexpr Point2D& operator-=(const Vector2D<U>& rhs) noexcept(noexcept(x -= rhs.x)) {
            x -= rhs.x;
            y -= rhs.y;
            return *this;
        }

        constexpr explicit operator Vector2D<T>() const noexcept(noexcept(Vector2D<T>{x, y})) {
            return Vector2D<T>{x, y};
        }

        constexpr T squared_norm() const noexcept(noexcept(x * x + y * y)) {
            return x * x + y * y;
        }

        constexpr T norm() const noexcept(noexcept(std::sqrt(squared_norm()))) requires requires { std::sqrt(squared_norm()); } {
            return std::sqrt(squared_norm());
        }
    };

    template<Numeric U, Numeric V> requires requires { std::declval<const U&>() + std::declval<const V&>(); }
    constexpr Point2D<AdditionResultOf<const U&, const V&>> operator+(const Point2D<U>& lhs, const Vector2D<V>& rhs) noexcept(
        noexcept(Point2D<AdditionResultOf<const U&, const V&>>{lhs.x + rhs.x, lhs.y + rhs.y})
    ) {
        return Point2D<AdditionResultOf<const U&, const V&>>{lhs.x + rhs.x, lhs.y + rhs.y};
    }

    template<Numeric U, Numeric V> requires requires { std::declval<const U&>() + std::declval<const V&>(); }
    constexpr Point2D<AdditionResultOf<const U&, const V&>> operator+(const Vector2D<U>& lhs, const Point2D<V>& rhs) noexcept(
        noexcept(Point2D<AdditionResultOf<const U&, const V&>>{lhs.x + rhs.x, lhs.y + rhs.y})
    ) {
        return Point2D<AdditionResultOf<const U&, const V&>>{lhs.x + rhs.x, lhs.y + rhs.y};
    }

    template<Numeric U, Numeric V> requires requires { std::declval<const U&>() - std::declval<const V&>(); }
    constexpr Point2D<SubtractionResultOf<const U&, const V&>> operator-(const Point2D<U>& lhs, const Vector2D<V>& rhs) noexcept(
        noexcept(Point2D<SubtractionResultOf<const U&, const V&>>{lhs.x - rhs.x, lhs.y - rhs.y})
    ) {
        return Point2D<SubtractionResultOf<const U&, const V&>>{lhs.x - rhs.x, lhs.y - rhs.y};
    }

    template<Numeric U, Numeric V> requires requires { std::declval<const U&>() - std::declval<const V&>(); }
    constexpr Vector2D<SubtractionResultOf<const U&, const V&>> operator-(const Point2D<U>& lhs, const Point2D<V>& rhs) noexcept(
        noexcept(Vector2D<SubtractionResultOf<const U&, const V&>>{lhs.x - rhs.x, lhs.y - rhs.y})
    ) {
        return Vector2D<SubtractionResultOf<const U&, const V&>>{lhs.x - rhs.x, lhs.y - rhs.y};
    }
}
