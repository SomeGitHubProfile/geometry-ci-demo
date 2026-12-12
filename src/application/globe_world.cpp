#include <geometry/application/globe/globe_world.hpp>

constexpr geometry::application::globe::GlobeWorld::GlobeWorld(
    const domain::types::Sphere& sphere,
    const Camera& camera,
    const double min_camera_distance,
    const double max_camera_distance
)
    : sphere_{sphere}
    , camera_{camera}
    , min_camera_distance_{std::max(min_camera_distance, sphere.radius * min_camera_distance_factor)}
    , max_camera_distance_{std::clamp(
        max_camera_distance,
        min_camera_distance_,
        sphere.radius * max_camera_distance_factor
    )}
{
    sphere_.validate();
    camera_.distance = std::clamp(camera_.distance, min_camera_distance_, max_camera_distance_);
}

constexpr geometry::application::globe::GlobeWorld::GlobeWorld(
    const domain::types::Sphere& sphere,
    const Camera& camera
)
: GlobeWorld(
    sphere,
    camera,
    sphere.radius * min_camera_distance_factor,
    sphere.radius * max_camera_distance_factor
) {}

const geometry::domain::types::Sphere& geometry::application::globe::GlobeWorld::sphere() const noexcept {
    return sphere_;
}

const geometry::application::globe::Camera& geometry::application::globe::GlobeWorld::camera() const noexcept {
    return camera_;
}

void geometry::application::globe::GlobeWorld::rotate_camera(const double delta_pitch_degrees, const double delta_yaw_degrees) noexcept {
    camera_.rotate(delta_pitch_degrees, delta_yaw_degrees);
}

void geometry::application::globe::GlobeWorld::zoom_camera(const double zoom_factor) noexcept {
    camera_.distance = std::clamp(camera_.distance * zoom_factor, min_camera_distance_, max_camera_distance_);
}
