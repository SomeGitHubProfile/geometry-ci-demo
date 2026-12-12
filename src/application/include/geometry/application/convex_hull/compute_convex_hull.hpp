#pragma once

#include <geometry/application/convex_hull/convex_hull_use_case.hpp>

namespace geometry::application {
    class ComputeConvexHull final : public ConvexHullUseCase {
    public:
        [[nodiscard]] std::vector<maths::types::Point2D<>> execute(std::span<const maths::types::Point2D<>> points) const override;
    };
}
