#pragma once

#include <algorithm>
#include <cmath>

namespace geometry::application::globe {
    struct Camera final {
        static constexpr double minimum_pitch{-89};
        static constexpr double maximum_pitch{89};

        double pitch_degrees{0};
        double yaw_degrees{0};
        double distance{};

        void rotate(const double delta_pitch_degrees, const double delta_yaw_degrees) noexcept {
            pitch_degrees = std::clamp(pitch_degrees + delta_pitch_degrees, minimum_pitch, maximum_pitch);
            yaw_degrees = std::remainder(yaw_degrees + delta_yaw_degrees, 360.);
        }
    };
}
