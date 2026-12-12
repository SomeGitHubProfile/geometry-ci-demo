#pragma once

#include <geometry/domain/types/sphere.hpp>
#include <geometry/application/globe/camera.hpp>

namespace geometry::application::globe {
    class GlobeUseCase {
    public:
        virtual ~GlobeUseCase() = default;

        [[nodiscard]] virtual const domain::types::Sphere& sphere() const noexcept = 0;
        [[nodiscard]] virtual const Camera& camera() const noexcept = 0;

        virtual void rotate_camera(double delta_pitch_degrees, double delta_yaw_degrees) noexcept = 0;
        virtual void zoom_camera(double zoom_factor) noexcept = 0;
    };
}
