#pragma once

#include <geometry/ui/render/globe/fov.hpp>

namespace geometry::ui::render::backend::globe {
    struct Perspective final {
        render::globe::Fov fov{};
        float aspect_ratio{};

        constexpr bool operator==(const Perspective&) const noexcept = default;
    };
}
