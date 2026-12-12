#pragma once

#include <concepts>

namespace geometry::domain::types {
    template<std::floating_point T = double>
    struct GeographicCoordinates {
        T latitude{};
        T longitude{};
    };
}
