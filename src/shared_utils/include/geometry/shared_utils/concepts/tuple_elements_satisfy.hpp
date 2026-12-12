#pragma once

#include <tuple>

#include <geometry/shared_utils/concepts/type_trait.hpp>
#include <geometry/shared_utils/type_traits/logarithmic_index_sequence.hpp>
#include <geometry/shared_utils/type_traits/logical_fold_operations.hpp>

namespace geometry::shared_utils::details::tuple_elements_satisfy {
    template<typename T, template<typename> typename ConceptWrapper>
    concept SatisfiesConceptWrapper = IsValueTypeTrait<ConceptWrapper<T>> && ConceptWrapper<T>::value;

    template<
        typename Tuple,
        template<typename> typename ConceptWrapper,
        typename LogicalFoldOperation
    >
    concept TupleElementsSatisfy = IsLogicalFoldOperation<LogicalFoldOperation> &&
        []<size_t... TupleIndices>(std::index_sequence<TupleIndices...>) {
            return LogicalFoldOperation{}(
                SatisfiesConceptWrapper<
                    std::tuple_element_t<
                        TupleIndices,
                        Tuple
                    >,
                    ConceptWrapper
                >...
            );
        }(logarithmically_make_index_sequence<std::tuple_size_v<Tuple>>());
}

namespace geometry::shared_utils {
    template<typename Tuple, template<typename> typename ConceptWrapper>
    concept AllTupleElementsSatisfy = details::tuple_elements_satisfy::TupleElementsSatisfy<Tuple, ConceptWrapper, conjunction>;

    template<typename Tuple, template<typename> typename ConceptWrapper>
    concept AnyTupleElementSatisfy = details::tuple_elements_satisfy::TupleElementsSatisfy<Tuple, ConceptWrapper, disjunction>;
}
