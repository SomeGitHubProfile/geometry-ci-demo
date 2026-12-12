#pragma once

namespace geometry::ui::render::globe {
    struct Camera final {
        float pitch_degrees{};
        float yaw_degrees{};
        float distance{};

        constexpr bool operator==(const Camera&) const noexcept = default;
    };
}
