#pragma once

#include <tuple>

#include <geometry/shared_utils/type_traits/logarithmic_index_sequence.hpp>

namespace geometry::shared_utils::detail::cartesian_product {
    template<size_t... TuplesSizes>
    consteval size_t get_index_in_tuple(const size_t flat_index, const size_t tuple_index) {
        constexpr size_t number_of_tuples = sizeof...(TuplesSizes);
        constexpr size_t tuples_sizes[] = {TuplesSizes...};
        size_t blocks_before = flat_index;
        for (
            size_t current_tuple_index = number_of_tuples - 1;
            current_tuple_index > tuple_index;
            --current_tuple_index
        ) {
            blocks_before /= tuples_sizes[current_tuple_index];
        }
        return blocks_before % tuples_sizes[tuple_index];
    }
}

using namespace geometry::shared_utils::detail::cartesian_product;

namespace geometry::shared_utils {
    template<typename... Tuples>
    class CartesianProduct {
        template<size_t FlatIndex, size_t... TupleIndices>
        static consteval auto make_cartesian_product_element(std::index_sequence<TupleIndices...>) -> std::tuple<
            std::tuple_element_t<
                get_index_in_tuple<std::tuple_size_v<Tuples>...>(FlatIndex, TupleIndices),
                Tuples
            >...
        >;

        template<size_t... FlatIndicesSequence>
        static consteval auto make_cartesian_product(std::index_sequence<FlatIndicesSequence...>) -> std::tuple<
            decltype(make_cartesian_product_element<FlatIndicesSequence>(std::index_sequence_for<Tuples...>{}))...
        >;

    public:
        static constexpr size_t size = (std::tuple_size_v<Tuples> * ...);
        using type = decltype(make_cartesian_product(logarithmically_make_index_sequence<size>{}));
    };

    template<typename... Tuples>
    using CartesianProduct_t = CartesianProduct<Tuples...>::type;
}
