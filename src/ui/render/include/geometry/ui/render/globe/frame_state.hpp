#pragma once

#include <geometry/ui/render/globe/camera.hpp>
#include <geometry/ui/render/globe/sphere.hpp>
#include <geometry/ui/render/globe/globe_detail.hpp>
#include <geometry/ui/render/globe/fov.hpp>

namespace geometry::ui::render::globe {
    struct FrameState final {
        Sphere sphere{};
        GlobeDetail globe_detail{};
        Camera camera{};
        Fov fov{};
        bool show_grid{};

        constexpr bool operator==(const FrameState&) const noexcept = default;
    };
}
