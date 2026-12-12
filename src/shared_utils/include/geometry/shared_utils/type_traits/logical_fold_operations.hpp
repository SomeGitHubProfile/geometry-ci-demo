#pragma once

#include <concepts>

namespace geometry::shared_utils::details::logical_fold_operations {
    struct LogicalFoldOperationsBase {};
}

using namespace geometry::shared_utils::details::logical_fold_operations;

namespace geometry::shared_utils {
    template<typename T>
    concept IsLogicalFoldOperation = std::derived_from<T, LogicalFoldOperationsBase>;

    struct conjunction : LogicalFoldOperationsBase {
        template<typename... Bools>
        consteval bool operator()(Bools... bools) const {
            return (bools && ...);
        }
    };

    struct disjunction : LogicalFoldOperationsBase {
        template<typename... Bools>
        consteval bool operator()(Bools... bools) const {
            return (bools || ...);
        }
    };
}
