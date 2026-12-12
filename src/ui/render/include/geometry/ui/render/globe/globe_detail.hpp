#pragma once

#include <geometry/ui/render/globe/sphere_detail.hpp>
#include <geometry/ui/render/globe/grid_detail.hpp>

namespace geometry::ui::render::globe {
    struct GlobeDetail final {
        SphereDetail sphere{};
        GridDetail grid{};

        constexpr bool operator==(const GlobeDetail&) const noexcept = default;
    };
}
