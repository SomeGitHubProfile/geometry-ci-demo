#include <geometry/ui/render/backend/globe/sphere_mesh.hpp>

#include <cmath>
#include <numbers>

#include <geometry/ui/render/types/vector.hpp>

namespace {
    using namespace geometry::ui::render::types;
    using namespace geometry::ui::render::globe;
    using namespace geometry::ui::render::backend::globe;

    constexpr double pi = std::numbers::pi_v<double>;
    constexpr double two_pi = 2 * pi;
    constexpr double half_pi = pi / 2;

    [[nodiscard]] constexpr Vec3f make_normal(const double latitude, const double longitude) {
        const double cos_latitude = std::cos(latitude);
        return {
            static_cast<float>(std::cos(longitude) * cos_latitude),
            static_cast<float>(std::sin(longitude) * cos_latitude),
            static_cast<float>(std::sin(latitude))
        };
    }

    [[nodiscard]] constexpr Vec3f make_sphere_point(const Vec3f& center, const Vec3f& normal, const float radius) {
        return sum_vec3(center, scale_vec3(normal, radius));
    }

    [[nodiscard]] constexpr Vec3f make_sphere_point(const Vec3f& center, const double latitude, const double longitude, const float radius) {
        return make_sphere_point(center, make_normal(latitude, longitude), radius);
    }

    [[nodiscard]] constexpr SphereVertex make_vertex(const Vec3f& center, const double latitude, const double longitude, const float radius) {
        const auto normal = make_normal(latitude, longitude);
        return {
            .position = make_sphere_point(center, normal, radius),
            .normal = normal
        };
    }

    constexpr std::uint32_t calculate_sphere_vertex_count(const SphereDetail& detail) noexcept {
        return 2 + detail.parallels * detail.meridians;
    }

    constexpr std::uint32_t calculate_grid_vertex_count(const GridDetail& detail) noexcept {
        return 2 * (detail.parallels + detail.meridians) * detail.line_segments;
    }

    constexpr double calculate_parallel_step(const std::uint32_t parallels) noexcept {
        return pi / (parallels + 1);
    }

    constexpr double calculate_meridian_step(const std::uint32_t meridians) noexcept {
        return two_pi / meridians;
    }

    constexpr double calculate_latitude(const std::uint32_t parallel, const double parallel_step) noexcept {
        return half_pi - parallel * parallel_step;
    }

    constexpr double calculate_longitude(const std::uint32_t meridian, const double meridian_step) noexcept {
        return meridian * meridian_step;
    }

    constexpr void append_triangle(
        std::vector<std::uint32_t>& indices,
        const std::uint32_t v0,
        const std::uint32_t v1,
        const std::uint32_t v2
    ) {
        indices.push_back(v0);
        indices.push_back(v1);
        indices.push_back(v2);
    }

    constexpr void append_quadrilateral(
        std::vector<std::uint32_t>& indices,
        const std::uint32_t v0,
        const std::uint32_t v1,
        const std::uint32_t v2,
        const std::uint32_t v3
    ) {
        append_triangle(indices, v0, v1, v2);
        append_triangle(indices, v2, v3, v0);
    }

    constexpr std::vector<SphereVertex> build_sphere_vertices(const SphereView sphere_view) {
        const auto& sphere = sphere_view.sphere;
        const auto& detail = sphere_view.detail;

        std::vector<SphereVertex> vertices;
        vertices.reserve(calculate_sphere_vertex_count(detail));

        // North Pole
        vertices.push_back({
            .position = sum_vec3(sphere.center, {0, 0, sphere.radius}),
            .normal = Vec3f{0, 0, 1}
        });

        // Intermediate vertices
        const auto parallel_step = calculate_parallel_step(detail.parallels);;
        const auto meridian_step = calculate_meridian_step(detail.meridians);
        for (std::uint32_t parallel = 0; parallel < detail.parallels; ++parallel) {
            const auto latitude = calculate_latitude(parallel + 1, parallel_step);
            for (std::uint32_t meridian = 0; meridian < detail.meridians; ++meridian) {
                const auto longitude = calculate_longitude(meridian, meridian_step);
                vertices.push_back(make_vertex(sphere.center, latitude, longitude, sphere.radius));
            }
        }

        // South Pole
        vertices.push_back({
            .position = sum_vec3(sphere.center, {0, 0, -sphere.radius}),
            .normal = Vec3f{0, 0, -1}
        });
        return vertices;
    }

    constexpr std::vector<std::uint32_t> build_sphere_indices(const SphereDetail& detail) {
        const std::uint32_t triangles_count = 2 * detail.parallels * detail.meridians;
        const std::uint32_t index_count = 3 * triangles_count;

        std::vector<std::uint32_t> indices;
        indices.reserve(index_count);

        constexpr std::uint32_t north_pole = 0;
        constexpr std::uint32_t first_parallel_offset = 1;

        // North Pole fan
        for (std::uint32_t meridian = 0; meridian < detail.meridians; ++meridian) {
            const std::uint32_t next_meridian = (meridian + 1) % detail.meridians;
            append_triangle(
                indices,
                north_pole,
                first_parallel_offset + meridian,
                first_parallel_offset + next_meridian
            );
        }

        // Intermediate indices
        for (std::uint32_t parallel = 0; parallel < detail.parallels - 1; ++parallel) {
            const std::uint32_t upper_parallel_offset = first_parallel_offset + parallel * detail.meridians;
            const std::uint32_t lower_parallel_offset = upper_parallel_offset + detail.meridians;

            for (std::uint32_t meridian = 0; meridian < detail.meridians; ++meridian) {
                const std::uint32_t next_meridian = (meridian + 1) % detail.meridians;
                const std::uint32_t upper_left = upper_parallel_offset + meridian;
                const std::uint32_t upper_right = upper_parallel_offset + next_meridian;
                const std::uint32_t lower_left = lower_parallel_offset + meridian;
                const std::uint32_t lower_right = lower_parallel_offset + next_meridian;
                append_quadrilateral(
                    indices,
                    lower_left,
                    lower_right,
                    upper_right,
                    upper_left
                );
            }
        }

        const std::uint32_t south_pole = calculate_sphere_vertex_count(detail) - 1;
        const std::uint32_t last_parallel_offset = first_parallel_offset + (detail.parallels - 1) * detail.meridians;

        // South Pole fan
        for (std::uint32_t meridian = 0; meridian < detail.meridians; ++meridian) {
            const std::uint32_t next_meridian = (meridian + 1) % detail.meridians;
            append_triangle(
                indices,
                south_pole,
                last_parallel_offset + next_meridian,
                last_parallel_offset + meridian
            );
        }
        return indices;
    }

    void append_line_segment(
        std::vector<Vec3f>& vertices,
        const Vec3f& a,
        const Vec3f& b
    ) {
        vertices.push_back(a);
        vertices.push_back(b);
    }

    [[nodiscard]] constexpr std::vector<Vec3f> build_grid_vertices(const GridView grid_view) {
        const auto& sphere = grid_view.sphere;
        const auto& detail = grid_view.detail;

        std::vector<Vec3f> vertices;
        vertices.reserve(calculate_grid_vertex_count(detail));

        const float grid_radius = sphere.radius * detail.elevation_scale;
        const auto parallel_step = calculate_parallel_step(detail.parallels);
        const auto meridian_step = calculate_meridian_step(detail.meridians);
        const auto parallel_segment_step = calculate_parallel_step(detail.line_segments - 1);
        const auto meridian_segment_step = calculate_meridian_step(detail.line_segments);

        // Parallels
        for (std::uint32_t parallel = 0; parallel < detail.parallels; ++parallel) {
            const auto latitude = calculate_latitude(parallel + 1, parallel_step);
            for (std::uint32_t meridian = 0; meridian < detail.line_segments; ++meridian) {
                const auto longitude = calculate_longitude(meridian, meridian_segment_step);
                const auto next_longitude = calculate_longitude((meridian + 1) % detail.line_segments, meridian_segment_step);
                append_line_segment(
                    vertices,
                    make_sphere_point(sphere.center, latitude, longitude, grid_radius),
                    make_sphere_point(sphere.center, latitude, next_longitude, grid_radius)
                );
            }
        }

        // Meridians
        for (std::uint32_t meridian = 0; meridian < detail.meridians; ++meridian) {
            const auto longitude = calculate_longitude(meridian, meridian_step);
            for (std::uint32_t parallel = 0; parallel < detail.line_segments; ++parallel) {
                const auto latitude = calculate_latitude(parallel, parallel_segment_step);
                const auto next_latitude = calculate_latitude(parallel + 1, parallel_segment_step);
                append_line_segment(
                    vertices,
                    make_sphere_point(sphere.center, latitude, longitude, grid_radius),
                    make_sphere_point(sphere.center, next_latitude, longitude, grid_radius)
                );
            }
        }
        return vertices;
    }
}

SphereMesh geometry::ui::render::backend::globe::build_sphere(const SphereView sphere_view) {
    return {
        .vertices = build_sphere_vertices(sphere_view),
        .indices = build_sphere_indices(sphere_view.detail)
    };
}

GridMesh geometry::ui::render::backend::globe::build_grid(const GridView grid_view) {
    return {build_grid_vertices(grid_view)};
}
