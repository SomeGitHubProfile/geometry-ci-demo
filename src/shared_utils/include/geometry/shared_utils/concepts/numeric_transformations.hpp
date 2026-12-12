#pragma once

#include <geometry/shared_utils/concepts/numeric.hpp>

namespace geometry::shared_utils::detail::numeric_transformations {
    template<typename From, typename To>
    concept UniformInitializableFrom = requires {
        { To{std::declval<From>()} };
    };
}

using namespace geometry::shared_utils::detail::numeric_transformations;

namespace geometry::shared_utils {
    template<typename From, typename To>
    concept NumericUniformInitializableFrom = Numeric<From> && Numeric<To> && UniformInitializableFrom<From, To>;

    template<typename From, typename To>
    concept NumericUniformInitializableFromLref = Numeric<From> && Numeric<To> && UniformInitializableFrom<typename AllModifiers<From>::lref, To>;

    template<typename From, typename To>
    concept NumericUniformInitializableFromCLref = Numeric<From> && Numeric<To> && UniformInitializableFrom<typename AllModifiers<From>::clref, To>;

    template<typename From, typename To>
    concept NumericUniformInitializableFromUniversalRef = Numeric<std::remove_reference_t<From>> && Numeric<To> && UniformInitializableFrom<From, To>;


    template<typename From, typename To>
    concept NumericImplicitlyConvertibleTo = NumericUniformInitializableFrom<From, To> && std::convertible_to<From, To>;

    template<typename From, typename To>
    concept NumericLrefImplicitlyConvertibleTo = NumericUniformInitializableFromLref<From, To> && std::convertible_to<typename AllModifiers<From>::lref, To>;

    template<typename From, typename To>
    concept NumericCLrefImplicitlyConvertibleTo = NumericUniformInitializableFromCLref<From, To> && std::convertible_to<typename AllModifiers<From>::clref, To>;

    template<typename From, typename To>
    concept NumericUniversalRefImplicitlyConvertibleTo = NumericUniformInitializableFromUniversalRef<From, To> && std::convertible_to<From, To>;


    template<typename From, typename To>
    concept NumericExplicitlyConvertibleTo = NumericUniformInitializableFrom<From, To> && !std::convertible_to<From, To>;

    template<typename From, typename To>
    concept NumericLrefExplicitlyConvertibleTo = NumericUniformInitializableFromLref<From, To> && !std::convertible_to<typename AllModifiers<From>::lref, To>;

    template<typename From, typename To>
    concept NumericCLrefExplicitlyConvertibleTo = NumericUniformInitializableFromCLref<From, To> && !std::convertible_to<typename AllModifiers<From>::clref, To>;

    template<typename From, typename To>
    concept NumericUniversalRefExplicitlyConvertibleTo = NumericUniformInitializableFromUniversalRef<From, To> && !std::convertible_to<From, To>;


    template<typename To, typename... From>
    concept AnyNumericExplicitlyConvertibleTo = (NumericExplicitlyConvertibleTo<From, To> || ...);

    template<typename To, typename... From>
    concept AnyNumericUniversalRefExplicitlyConvertibleTo = (NumericUniversalRefExplicitlyConvertibleTo<From, To> || ...);
}
