#pragma once

#include <cmath>

#include <geometry/maths/types/point2d.hpp>
#include <geometry/maths/types/vector3d.hpp>

using namespace  geometry::shared_utils;

namespace geometry::maths::types {
    template<Numeric T = double>
    struct Point3D final {
        T x{}, y{}, z{};

        constexpr Point3D() noexcept(std::is_nothrow_default_constructible_v<T>) = default;
        constexpr Point3D(const Point3D& rhs) noexcept(std::is_nothrow_copy_constructible_v<T>) = default;
        constexpr Point3D(Point3D&& rhs) noexcept(std::is_nothrow_move_constructible_v<T>) = default;
        constexpr Point3D& operator=(const Point3D&) noexcept(std::is_nothrow_copy_assignable_v<T>) = default;
        constexpr Point3D& operator=(Point3D&&) noexcept(std::is_nothrow_move_assignable_v<T>) = default;
        constexpr auto operator<=>(const Point3D&) const = default;

        template<
            NumericUniformInitializableFromUniversalRef<T> U,
            NumericUniformInitializableFromUniversalRef<T> V,
            NumericUniformInitializableFromUniversalRef<T> W
        >
        constexpr explicit(AnyNumericUniversalRefExplicitlyConvertibleTo<T, U, V, W>) Point3D(U&& x, V&& y, W&& z) noexcept(
            std::is_nothrow_constructible_v<T, U> && std::is_nothrow_constructible_v<T, V> && std::is_nothrow_constructible_v<T, W>
        ) : x{std::forward<U>(x)}, y{std::forward<V>(y)}, z{std::forward<W>(z)} {}

        template <NumericUniformInitializableFromCLref<T> U> requires (!std::same_as<T, U>)
        constexpr explicit(NumericCLrefExplicitlyConvertibleTo<U, T>) Point3D(const Point3D<U>& rhs) noexcept(
            std::is_nothrow_constructible_v<T, const U&>
        ) : x{rhs.x}, y{rhs.y}, z{rhs.z} {}

        template <NumericUniformInitializableFromCLref<T> U>
        constexpr explicit Point3D(const Vector3D<U>& rhs) noexcept(
            std::is_nothrow_constructible_v<T, const U&>
        ) : x{rhs.x}, y{rhs.y}, z{rhs.z} {}

        template <NumericUniformInitializableFromCLref<T> U>
        constexpr explicit Point3D(const Point2D<U>& rhs) noexcept(
            std::is_nothrow_constructible_v<T, const U&>
        ) : x{rhs.x}, y{rhs.y} {}

        template <NumericUniformInitializableFrom<T> U> requires (!std::same_as<T, U>)
        constexpr explicit(NumericExplicitlyConvertibleTo<U, T>) Point3D(Point3D<U>&& rhs) noexcept(
            std::is_nothrow_constructible_v<T, U>
        ) : x{std::move(rhs.x)}, y{std::move(rhs.y)}, z{std::move(rhs.z)} {}

        template <NumericUniformInitializableFrom<T> U>
        constexpr explicit Point3D(Vector3D<U>&& rhs) noexcept(
            std::is_nothrow_constructible_v<T, U>
        ) : x{std::move(rhs.x)}, y{std::move(rhs.y)}, z{std::move(rhs.z)} {}

        template <NumericUniformInitializableFrom<T> U>
        constexpr explicit Point3D(Point2D<U>&& rhs) noexcept(
            std::is_nothrow_constructible_v<T, U>
        ) : x{std::move(rhs.x)}, y{std::move(rhs.y)} {}

        template<Numeric U> requires requires { std::declval<T&>() += std::declval<const U&>(); }
        constexpr Point3D& operator+=(const Vector2D<U>& rhs) noexcept(noexcept(x += rhs.x)) {
            x += rhs.x;
            y += rhs.y;
            z += rhs.z;
            return *this;
        }

        template<Numeric U> requires requires { std::declval<T&>() -= std::declval<const U&>(); }
        constexpr Point3D& operator-=(const Vector2D<U>& rhs) noexcept(noexcept(x -= rhs.x)) {
            x -= rhs.x;
            y -= rhs.y;
            z -= rhs.z;
            return *this;
        }

        constexpr explicit operator Vector3D<T>() const noexcept(noexcept(Vector3D<T>{x, y})) {
            return Vector3D<T>{x, y, z};
        }

        constexpr Point2D<T> xy() const noexcept(noexcept(Point2D{x, y})) {
            return Point2D{x, y};
        }

        constexpr Point2D<T> xz() const noexcept(noexcept(Point2D{x, z})) {
            return Point2D{x, z};
        }

        constexpr Point2D<T> yz() const noexcept(noexcept(Point2D{y, z})) {
            return Point2D{y, z};
        }

        constexpr T squared_norm() const noexcept(noexcept(x * x + y * y + z * z)) {
            return x * x + y * y + z * z;
        }

        constexpr T norm() const noexcept(noexcept(std::sqrt(squared_norm()))) requires requires { std::sqrt(squared_norm()); } {
            return std::sqrt(squared_norm());
        }
    };

    template<Numeric U, Numeric V> requires requires { std::declval<const U&>() + std::declval<const V&>(); }
    constexpr Point3D<AdditionResultOf<const U&, const V&>> operator+(const Point3D<U>& lhs, const Vector3D<V>& rhs) noexcept(
        noexcept(Point3D<AdditionResultOf<const U&, const V&>>{lhs.x + rhs.x, lhs.y + rhs.y, lhs.z + rhs.z})
    ) {
        return Point3D<AdditionResultOf<const U&, const V&>>{lhs.x + rhs.x, lhs.y + rhs.y, lhs.z + rhs.z};
    }

    template<Numeric U, Numeric V> requires requires { std::declval<const U&>() + std::declval<const V&>(); }
    constexpr Point3D<AdditionResultOf<const U&, const V&>> operator+(const Vector3D<U>& lhs, const Point3D<V>& rhs) noexcept(
        noexcept(Point3D<AdditionResultOf<const U&, const V&>>{lhs.x + rhs.x, lhs.y + rhs.y, lhs.z + rhs.z})
    ) {
        return Point3D<AdditionResultOf<const U&, const V&>>{lhs.x + rhs.x, lhs.y + rhs.y, lhs.z + rhs.z};
    }

    template<Numeric U, Numeric V> requires requires { std::declval<const U&>() - std::declval<const V&>(); }
    constexpr Point3D<SubtractionResultOf<const U&, const V&>> operator-(const Point3D<U>& lhs, const Vector3D<V>& rhs) noexcept(
        noexcept(Point3D<SubtractionResultOf<const U&, const V&>>{lhs.x - rhs.x, lhs.y - rhs.y, lhs.z - rhs.z})
    ) {
        return Point3D<SubtractionResultOf<const U&, const V&>>{lhs.x - rhs.x, lhs.y - rhs.y, lhs.z - rhs.z};
    }

    template<Numeric U, Numeric V> requires requires { std::declval<const U&>() - std::declval<const V&>(); }
    constexpr Vector3D<SubtractionResultOf<const U&, const V&>> operator-(const Point3D<U>& lhs, const Point3D<V>& rhs) noexcept(
        noexcept(Vector3D<SubtractionResultOf<const U&, const V&>>{lhs.x - rhs.x, lhs.y - rhs.y, lhs.z - rhs.z})
    ) {
        return Vector3D<SubtractionResultOf<const U&, const V&>>{lhs.x - rhs.x, lhs.y - rhs.y, lhs.z - rhs.z};
    }
}
