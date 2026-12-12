#pragma once

#include <geometry/ui/render/globe/sphere.hpp>
#include <geometry/ui/render/globe/grid_detail.hpp>

using namespace geometry::ui::render::globe;

namespace geometry::ui::render::backend::globe {
    struct GridView final {
        const Sphere& sphere;
        const GridDetail& detail;
    };
}
