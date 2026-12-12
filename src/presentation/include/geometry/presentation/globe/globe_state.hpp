#pragma once

#include <geometry/presentation/globe/globe_detail_settings.hpp>
#include <geometry/application/globe/globe_world.hpp>


namespace geometry::presentation::globe {
    struct GlobeState final {
        application::globe::GlobeWorld world{};
        GlobeDetailSettings detail_settings{};
        bool show_grid{true};
        bool playing{false};
    };
}
