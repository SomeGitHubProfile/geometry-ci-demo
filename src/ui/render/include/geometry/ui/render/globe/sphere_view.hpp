#pragma once

#include <geometry/ui/render/globe/sphere.hpp>
#include <geometry/ui/render/globe/sphere_detail.hpp>

using namespace geometry::ui::render::globe;

namespace geometry::ui::render::backend::globe {
    struct SphereView final {
        const Sphere& sphere;
        const SphereDetail& detail;
    };
}
