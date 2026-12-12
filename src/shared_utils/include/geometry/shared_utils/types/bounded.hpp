#pragma once

#include <algorithm>

#include <geometry/shared_utils/concepts/numeric.hpp>

namespace geometry::shared_utils {
    template <Numeric T, T Min, T Max> requires (Min <= Max)
    struct BoundedNumeric {
        static constexpr T min = Min;
        static constexpr T max = Max;
        using type = T;

        T value{Min};

        constexpr BoundedNumeric() noexcept = default;
        constexpr BoundedNumeric(const BoundedNumeric& rhs) noexcept : value{std::clamp(rhs.value, Min, Max)} {}
        constexpr BoundedNumeric(BoundedNumeric&& rhs) noexcept : value{std::clamp(std::move(rhs.value), Min, Max)} {}
        constexpr BoundedNumeric& operator=(const BoundedNumeric& rhs) noexcept {
            value = std::clamp(rhs.value, Min, Max);
            return *this;
        }
        constexpr BoundedNumeric& operator=(BoundedNumeric&& rhs) noexcept {
            value = std::clamp(std::move(rhs.value), Min, Max);
            return *this;
        }

        constexpr BoundedNumeric(const T& rhs) noexcept : value{std::clamp(rhs, Min, Max)} {}
        constexpr BoundedNumeric(T&& rhs) noexcept : value{std::clamp(std::move(rhs), Min, Max)} {}
        constexpr BoundedNumeric& operator=(const T& rhs) noexcept {
            value = std::clamp(rhs, Min, Max);
            return *this;
        }
        constexpr BoundedNumeric& operator=(T&& rhs) noexcept {
            value = std::clamp(std::move(rhs), Min, Max);
            return *this;
        }

        constexpr operator T() const noexcept {
            return value;
        }

        constexpr void clamp() noexcept {
            value = std::clamp(value, Min, Max);
        }
    };

    template <typename>
    inline constexpr bool is_bounded_numeric_v = false;

    template <Numeric T, T Min, T Max>
    inline constexpr bool is_bounded_numeric_v<BoundedNumeric<T, Min, Max>> = true;

    template <typename T>
    concept IsBoundedNumeric = is_bounded_numeric_v<std::remove_cv_t<T>>;

    template<Numeric T, T Min, T Max>
    struct Bounds {
        static constexpr T min = Min;
        static constexpr T max = Max;
        using type = T;
    };

    template <typename Class, IsBoundedNumeric Field>
    consteval auto get_bounds(Field Class::*) {
        return Bounds<typename Field::type, Field::min, Field::max>{};
    }

    template <IsBoundedNumeric Field>
    consteval auto get_bounds_pair() {
        return std::pair{Field::min, Field::max};
    }

    template <typename Class, IsBoundedNumeric Field>
    consteval auto get_bounds_pair(Field Class::*) {
        return get_bounds_pair<Field>;
    }
}
