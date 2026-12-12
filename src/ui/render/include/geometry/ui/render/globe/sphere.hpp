#pragma once

#include <geometry/ui/render/types/vector.hpp>

namespace geometry::ui::render::globe {
    struct Sphere final {
        types::Vec3f center{};
        float radius{};

        constexpr bool operator==(const Sphere&) const noexcept = default;
    };
}
