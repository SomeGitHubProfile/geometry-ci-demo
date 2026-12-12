#pragma once

#include <concepts>

#include <geometry/shared_utils/concepts/tuple_elements_satisfy.hpp>
#include <geometry/shared_utils/concepts/clean.hpp>
#include <geometry/shared_utils/type_traits/all_modifiers.hpp>
#include <geometry/shared_utils/type_traits/cartesian_product.hpp>

namespace geometry::shared_utils::detail::numeric {
    template<typename T, bool include_volatile = false>
    struct Modifiers {
        using clean = std::tuple<typename AllModifiers<T>::clean>;

        using non_const_lrefs = std::conditional_t<
            include_volatile,
            std::tuple<typename AllModifiers<T>::lref, typename AllModifiers<T>::v_lref>,
            std::tuple<typename AllModifiers<T>::lref>
        >;

        using without_lref = std::conditional_t<
            include_volatile,
            typename AllModifiers<T>::without_lref,
            typename AllModifiers<T>::without_volatile::without_lref
        >;

        using all = std::conditional_t<
            include_volatile,
            typename AllModifiers<T>::all,
            typename AllModifiers<T>::without_volatile::all
        >;
    };

    template<typename T>
    concept IncrementableDecrementable = Clean<T> && requires {
        { std::declval<T&>()++ } -> std::same_as<T>;
        { std::declval<T&>()-- } -> std::same_as<T>;

        { ++std::declval<T&>() } -> std::same_as<T&>;
        { --std::declval<T&>() } -> std::same_as<T&>;
    };

    template<typename T, typename R>
    concept IsUnaryArithmeticOperable = requires {
        { +std::declval<T>() } -> std::convertible_to<R>;
        { -std::declval<T>() } -> std::convertible_to<R>;
    };

    template<typename Tuple>
    struct UnaryArithmeticOperableTypeTrait {
        using T = std::tuple_element_t<0, Tuple>;
        using R = std::tuple_element_t<1, Tuple>;
        static constexpr bool value = IsUnaryArithmeticOperable<T, R>;
    };

    template<typename T, bool check_volatile = false>
    concept UnaryArithmeticOperable = Clean<T> && AllTupleElementsSatisfy<
        CartesianProduct_t<
            typename Modifiers<T, check_volatile>::all,
            typename Modifiers<T, check_volatile>::clean
        >,
        UnaryArithmeticOperableTypeTrait
    >;

    template<typename LHS, typename RHS, typename R>
    concept IsArithmeticAssignable = requires {
        { std::declval<LHS>() += std::declval<RHS>() } -> std::same_as<R>;
        { std::declval<LHS>() -= std::declval<RHS>() } -> std::same_as<R>;
        { std::declval<LHS>() *= std::declval<RHS>() } -> std::same_as<R>;
        { std::declval<LHS>() /= std::declval<RHS>() } -> std::same_as<R>;
    };

    template<typename Tuple>
    struct ArithmeticAssignableTypeTrait {
        using LHS = std::tuple_element_t<0, Tuple>;
        using RHS = std::tuple_element_t<1, Tuple>;
        using R = LHS;
        static constexpr bool value = IsArithmeticAssignable<LHS, RHS, R>;
    };

    template<typename T, bool check_volatile = false>
    concept ArithmeticAssignable = Clean<T> && AllTupleElementsSatisfy<
        CartesianProduct_t<
            typename Modifiers<T, check_volatile>::non_const_lrefs,
            typename Modifiers<T, check_volatile>::all
        >,
        ArithmeticAssignableTypeTrait
    >;

    template<typename LHS, typename RHS, typename R>
    concept IsBinaryArithmeticOperable = requires {
        { std::declval<LHS>() + std::declval<RHS>() } -> std::convertible_to<R>;
        { std::declval<LHS>() - std::declval<RHS>() } -> std::convertible_to<R>;
        { std::declval<LHS>() * std::declval<RHS>() } -> std::convertible_to<R>;
        { std::declval<LHS>() / std::declval<RHS>() } -> std::convertible_to<R>;
    };

    template<typename Tuple>
    struct BinaryArithmeticOperableTypeTrait {
        using LHS = std::tuple_element_t<0, Tuple>;
        using RHS = std::tuple_element_t<1, Tuple>;
        using R  = std::tuple_element_t<2, Tuple>;
        static constexpr bool value = IsBinaryArithmeticOperable<LHS, RHS, R>;
    };

    template<typename T, bool check_volatile = false>
    concept BinaryArithmeticOperable = Clean<T> && AllTupleElementsSatisfy<
        CartesianProduct_t<
            typename Modifiers<T, check_volatile>::all,
            typename Modifiers<T, check_volatile>::all,
            typename Modifiers<T, check_volatile>::without_lref
        >,
        BinaryArithmeticOperableTypeTrait
    >;

    template<typename T, bool check_volatile = false>
    concept NumericImpl = std::regular<std::remove_cv_t<T>> &&
        std::three_way_comparable<T> &&
        !std::same_as<std::remove_cvref_t<T>, bool> &&
        !std::same_as<std::remove_cvref_t<T>, char> &&
        !std::same_as<std::remove_cvref_t<T>, wchar_t> &&
        !std::same_as<std::remove_cvref_t<T>, char8_t> &&
        !std::same_as<std::remove_cvref_t<T>, char16_t> &&
        !std::same_as<std::remove_cvref_t<T>, char32_t> &&
        IncrementableDecrementable<std::remove_cv_t<T>> &&
        ArithmeticAssignable<std::remove_cv_t<T>, check_volatile> &&
        UnaryArithmeticOperable<std::remove_cv_t<T>, check_volatile> &&
        BinaryArithmeticOperable<std::remove_cv_t<T>, check_volatile>;
}

namespace geometry::shared_utils {
    template<typename T>
    concept Numeric = detail::numeric::NumericImpl<T>;

    template<typename T>
    concept StrictNumeric = detail::numeric::NumericImpl<T, true>;
}
