#pragma once

#include <geometry/presentation/orientation_predicate/orientation_predicate_view.hpp>

#include <memory>

namespace geometry::presentation::orientation_predicate {
    class OrientationPredicatePresenter final {
        struct Impl;
        std::unique_ptr<Impl> impl_;

    public:
        explicit OrientationPredicatePresenter(OrientationPredicateView& view);
        OrientationPredicatePresenter(const OrientationPredicatePresenter&) = delete;
        OrientationPredicatePresenter& operator=(const OrientationPredicatePresenter&) = delete;
        OrientationPredicatePresenter(OrientationPredicatePresenter&&) = delete;
        OrientationPredicatePresenter& operator=(OrientationPredicatePresenter&&) = delete;
        ~OrientationPredicatePresenter();
    };
}
