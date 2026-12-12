#pragma once

#include <tuple>

namespace geometry::shared_utils::detail::flat_tuple {
    template<typename T>
    consteval auto as_tuple(std::type_identity<T>) -> std::tuple<T>;

    template<typename... Ts>
    consteval auto as_tuple(std::type_identity<std::tuple<Ts...>>) -> std::tuple<Ts...>;
}

namespace geometry::shared_utils {
    template<typename... Args>
    using flat_tuple = decltype(std::tuple_cat(detail::flat_tuple::as_tuple(std::type_identity<Args>{})...));
}
