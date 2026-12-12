#pragma once

#include <geometry/application/globe/globe_use_case.hpp>
#include <geometry/domain/types/sphere.hpp>
#include <geometry/application/globe/camera.hpp>

namespace geometry::application::globe {
    class GlobeWorld : public GlobeUseCase {
    public:
        static constexpr double min_camera_distance_factor{1.2};
        static constexpr double default_camera_distance_factor{4};
        static constexpr double max_camera_distance_factor{9};

    private:
        domain::types::Sphere sphere_{};
        Camera camera_{.distance = sphere_.radius * default_camera_distance_factor};
        double min_camera_distance_{sphere_.radius * min_camera_distance_factor};
        double max_camera_distance_{sphere_.radius * max_camera_distance_factor};

    public:
        constexpr GlobeWorld() = default;

        constexpr GlobeWorld(
            const domain::types::Sphere& sphere,
            const Camera& camera,
            double min_camera_distance,
            double max_camera_distance
        );

        constexpr explicit GlobeWorld(
            const domain::types::Sphere& sphere,
            const Camera& camera = {
                .distance = default_camera_distance_factor
            }
        );

        [[nodiscard]] const domain::types::Sphere& sphere() const noexcept override;
        [[nodiscard]] const Camera& camera() const noexcept override;

        void rotate_camera(double delta_pitch_degrees, double delta_yaw_degrees) noexcept override;
        void zoom_camera(double zoom_factor) noexcept override;
    };
}
