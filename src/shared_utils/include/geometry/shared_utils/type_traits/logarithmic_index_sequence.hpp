#pragma once

#include <utility>

namespace geometry::shared_utils::details::logarithmic_index_sequence {
    template<typename IndexSequence1, typename IndexSequence2>
    struct merge_sequences;

    template<size_t... Indices1, size_t... Indices2>
    struct merge_sequences<std::index_sequence<Indices1...>, std::index_sequence<Indices2...>> {
        using type = std::index_sequence<Indices1..., (sizeof...(Indices1) + Indices2)...>;
    };

    template<size_t N>
    struct logarithmically_make_index_sequence_impl {
        using type = merge_sequences<
            typename logarithmically_make_index_sequence_impl<N / 2>::type,
            typename logarithmically_make_index_sequence_impl<N - N / 2>::type
        >::type;
    };

    template<>
    struct logarithmically_make_index_sequence_impl<0> {
        using type = std::index_sequence<>;
    };

    template<>
    struct logarithmically_make_index_sequence_impl<1> {
        using type = std::index_sequence<0>;
    };
}

using namespace geometry::shared_utils::details::logarithmic_index_sequence;

namespace geometry::shared_utils {
    template<size_t N>
    using logarithmically_make_index_sequence = logarithmically_make_index_sequence_impl<N>::type;
}
