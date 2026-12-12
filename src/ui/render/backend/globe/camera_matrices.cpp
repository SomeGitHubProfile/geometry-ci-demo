#include <geometry/ui/render/backend/globe/camera_matrices.hpp>

#include <cmath>
#include <numbers>

#include <geometry/ui/render/types/vector.hpp>

using namespace geometry::ui::render::types;
using namespace geometry::ui::render::backend::globe;
using geometry::ui::render::globe::Camera;

namespace {
    constexpr float deg2rad(const float degrees) noexcept {
        return degrees * (std::numbers::pi_v<float> / 180);
    }

    [[nodiscard]] Mat4f make_orbit_view_right_handed_z_up_row_major(const Camera& camera) noexcept {
        const auto yaw = deg2rad(camera.yaw_degrees);
        const auto pitch = deg2rad(camera.pitch_degrees);

        const auto pitch_cos = std::cos(pitch);

        const Vec3f normalized_position = {std::cos(yaw) * pitch_cos, std::sin(yaw) * pitch_cos, std::sin(pitch)};
        const auto position = scale_vec3(normalized_position, camera.distance);

        const auto back = normalized_position;
        const auto forward = neg_vec3(back);
        auto right = cross_vec3(forward, {0, 0, 1});
        if (squared_norm_vec3(right) < 1e-6) {
            right = {0, 1, 0};
        } else {
            normalize_vec3(right);
        }
        const auto up = cross_vec3(right, forward);

        return {
            right[0], right[1], right[2], -dot_vec3(right, position),
            up[0], up[1], up[2], -dot_vec3(up, position),
            back[0], back[1], back[2], dot_vec3(forward, position),
            0, 0, 0, 1
        };
    }
}

Mat4f geometry::ui::render::backend::globe::make_perspective_right_handed(
    const ProjectionConfig& config,
    const Perspective& perspective
) noexcept {
    const auto& [vertical_angle, near_plane, far_plane] = perspective.fov;
    const auto tan_half_fov = std::tan(deg2rad(vertical_angle) / 2);

    Mat4f m{};
    m[0] = 1 / (perspective.aspect_ratio * tan_half_fov);
    m[5] = (config.y_axis_direction == YAxisDirection::Down ? -1.f : 1.f) / tan_half_fov;
    m[14] = -1;

    if (config.depth_range == DepthRange::ZeroToOne) {
        m[10] = far_plane / (near_plane - far_plane);
        m[11] = (far_plane * near_plane) / (near_plane - far_plane);
    } else {
        m[10] = -(far_plane + near_plane) / (far_plane - near_plane);
        m[11] = -(2 * far_plane * near_plane) / (far_plane - near_plane);
    }
    return m;
}

TransformMatrices geometry::ui::render::backend::globe::compute_globe_matrices(
    const ProjectionConfig& config,
    const Camera& camera,
    const Perspective& perspective
) noexcept {
    return {
        .view_projection = mul_mat4(
            make_perspective_right_handed(config, perspective),
            make_orbit_view_right_handed_z_up_row_major(camera)
        ),
        .normal_matrix = {
            1, 0, 0,
            0, 1, 0,
            0, 0, 1
        }
    };
}
