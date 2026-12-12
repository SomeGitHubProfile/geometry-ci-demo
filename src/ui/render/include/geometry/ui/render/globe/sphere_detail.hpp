#pragma once

#include <cstdint>

namespace geometry::ui::render::globe {
    struct SphereDetail final {
        std::uint32_t parallels{};
        std::uint32_t meridians{};

        constexpr bool operator==(const SphereDetail&) const noexcept = default;
    };
}
