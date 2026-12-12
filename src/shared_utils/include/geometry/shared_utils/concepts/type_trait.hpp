#pragma once

#include <concepts>

namespace geometry::shared_utils {
    template<typename T, typename ValueType = bool>
    concept IsValueTypeTrait = requires {
        T::value;
        requires std::same_as<
            typename std::integral_constant<decltype(T::value), T::value>::value_type,
            const ValueType>;
    };
}
