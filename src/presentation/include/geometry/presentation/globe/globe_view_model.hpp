#pragma once

#include <geometry/maths/types/point3d.hpp>
#include <geometry/presentation/globe/globe_detail_settings.hpp>

namespace geometry::presentation::globe {
    struct CameraViewModel final {
        double pitch_degrees{};
        double yaw_degrees{};
        double distance{};

        constexpr bool operator==(const CameraViewModel&) const noexcept = default;
    };

    struct SphereViewModel final {
        maths::types::Point3D<> center{};
        double radius{};

        constexpr bool operator==(const SphereViewModel&) const noexcept = default;
    };

    struct GlobeViewModel final {
        CameraViewModel camera{};
        SphereViewModel sphere{};
        GlobeDetailSettings detail_settings{};
        bool show_grid{};
        bool playing{};

        constexpr bool operator==(const GlobeViewModel&) const noexcept = default;
    };
}
