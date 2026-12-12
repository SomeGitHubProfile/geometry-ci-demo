#pragma once

namespace geometry::ui::render::globe {
    struct Fov final {
        float vertical_angle{};
        float near_plane{};
        float far_plane{};

        constexpr bool operator==(const Fov&) const noexcept = default;
    };
}
