#pragma once

#include <geometry/shared_utils/types/bounded.hpp>

template<unsigned int Min, unsigned int Max>
using BoundedUnsignedInt = geometry::shared_utils::BoundedNumeric<unsigned int, Min, Max>;

template<unsigned int Max>
using UpperBoundedUnsignedInt = BoundedUnsignedInt<0, Max>;

namespace geometry::presentation::globe {
    struct SphereDetailSettings final {
        BoundedUnsignedInt<1, 128> parallels{32};
        BoundedUnsignedInt<3, 256> meridians{64};

        constexpr bool operator==(const SphereDetailSettings&) const noexcept = default;
    };

    struct GridDetailSettings final {
        UpperBoundedUnsignedInt<32> parallels{7};
        UpperBoundedUnsignedInt<64> meridians{12};
        BoundedUnsignedInt<3, 256> line_segments{64};
        shared_utils::BoundedNumeric<float, 1.002f, 10.f> elevation_scale{};

        constexpr bool operator==(const GridDetailSettings&) const noexcept = default;
    };

    struct GlobeDetailSettings final {
        SphereDetailSettings sphere_detail_settings{};
        GridDetailSettings grid_detail_settings{};

        constexpr bool operator==(const GlobeDetailSettings&) const noexcept = default;
    };
}
