#pragma once

#include <span>
#include <vector>

#include <geometry/maths/types/point2d.hpp>

namespace geometry::application {
    class ConvexHullUseCase {
    public:
        virtual ~ConvexHullUseCase() = default;

        [[nodiscard]] virtual std::vector<maths::types::Point2D<>> execute(std::span<const maths::types::Point2D<>> points) const = 0;
    };
}
