#pragma once

#include <cstdint>
#include <vector>

#include <geometry/ui/render/globe/sphere_view.hpp>
#include <geometry/ui/render/globe/grid_view.hpp>

using geometry::ui::render::types::Vec3f;
using namespace geometry::ui::render::globe;

namespace geometry::ui::render::backend::globe {
    struct SphereVertex final {
        Vec3f position{};
        Vec3f normal{};
    };

    struct SphereMesh final {
        std::vector<SphereVertex> vertices;
        std::vector<std::uint32_t> indices;
    };

    struct GridMesh final {
        std::vector<Vec3f> vertices;
    };

    [[nodiscard]] SphereMesh build_sphere(SphereView sphere_view);
    [[nodiscard]] GridMesh build_grid(GridView grid_view);
}
