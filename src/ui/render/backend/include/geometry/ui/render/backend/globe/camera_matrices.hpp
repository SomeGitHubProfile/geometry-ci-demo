#pragma once

#include <geometry/ui/render/types/matrix.hpp>
#include <geometry/ui/render/globe/camera.hpp>
#include <geometry/ui/render/backend/globe/perspective.hpp>

namespace geometry::ui::render::backend::globe {
    enum class YAxisDirection {
        Up, // OpenGL
        Down // Vulkan
    };

    enum class DepthRange {
        NegativeOneToOne, // [-1, 1] (OpenGL)
        ZeroToOne // [0, 1] (Vulkan / DirectX / Metal)
    };

    struct ProjectionConfig final {
        YAxisDirection y_axis_direction{};
        DepthRange depth_range{};

        static constexpr ProjectionConfig get_opengl_config() noexcept {
            return ProjectionConfig{
                .y_axis_direction = YAxisDirection::Up,
                .depth_range = DepthRange::NegativeOneToOne
            };
        }
    };

    struct TransformMatrices final {
        types::Mat4f view_projection{};
        types::Mat3f normal_matrix{};
    };

    [[nodiscard]] types::Mat4f make_perspective_right_handed(const ProjectionConfig& config, const Perspective& perspective) noexcept;
    [[nodiscard]] TransformMatrices compute_globe_matrices(const ProjectionConfig& config, const render::globe::Camera& camera, const Perspective& perspective) noexcept;
}
