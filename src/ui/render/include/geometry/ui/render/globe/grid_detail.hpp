#pragma once

#include <cstdint>

namespace geometry::ui::render::globe {
    struct GridDetail final {
        std::uint32_t parallels{};
        std::uint32_t meridians{};
        std::uint32_t line_segments{};
        float elevation_scale{};

        constexpr bool operator==(const GridDetail&) const noexcept = default;
    };
}
