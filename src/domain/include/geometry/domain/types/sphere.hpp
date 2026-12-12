#pragma once

#include <optional>
#include <algorithm>
#include <stdexcept>

#include <geometry/maths/types/point3d.hpp>
#include <geometry/maths/functions/dot_product.hpp>
#include <geometry/domain/types/geographic_coordinates.hpp>
#include <geometry/domain/types/ray3d.hpp>


using geometry::maths::types::Point3D;

namespace geometry::domain::types {
    struct Sphere {
        Point3D<> center{};
        double radius{1};

        constexpr void validate() const {
            if (!std::isfinite(radius) || radius <= 0) {
                throw std::invalid_argument{"Sphere radius must be finite and positive"};
            }
        }

        [[nodiscard]] constexpr Point3D<> to_point(const GeographicCoordinates<>& coordinates) const noexcept {
            const auto cos_lat = std::cos(coordinates.latitude);
            const Vector3D normal{
                cos_lat * std::cos(coordinates.longitude),
                cos_lat * std::sin(coordinates.longitude),
                std::sin(coordinates.latitude)
            };
            return center + normal * radius;
        }

        [[nodiscard]] constexpr GeographicCoordinates<> project_to_geographic_coordinates(const Point3D<>& point) const noexcept {
            const auto direction = (point - center).normalized();
            return {
                .latitude = std::asin(std::clamp(direction.z, -1., 1.)),
                .longitude = std::atan2(direction.y, direction.x)
            };
        }

        [[nodiscard]] constexpr std::optional<Point3D<>> intersect(const Ray3D<>& ray) const noexcept {
            /* Let P be point on a sphere, C - sphere center, R - sphere radius,
             * O - ray origin, D - ray direction, OC = O - C. Then:
             * ||P - C|| = R and P = O + t * D. Then
             * ||O + t * D - C|| = R
             * ||OC + t * D|| = R
             * <OC + t * D, OC + t * D> = R^2
             * All our templates (Point3D, Vector3D, Ray3D) use default double template param, so <x, y> = <y, x>. Then
             * ||D||^2 * t^2 + 2 * <OC, D> * t + ||OC||^2 - R^2 = 0
             */
            const auto oc = ray.origin - center;
            const auto a = ray.direction.squared_norm();
            if (a == 0) {
                return std::nullopt;
            }

            const auto b = maths::functions::dot_product(oc, ray.direction);
            const auto c = oc.squared_norm() - radius * radius;
            const auto discriminant = b * b - a * c;

            if (discriminant < 0) {
                return std::nullopt; // No intersections with the line containing the ray
            }

            const auto discriminant_sqrt = std::sqrt(discriminant);
            auto t = -b - discriminant_sqrt;
            if (t < 0) {
                t = -b + discriminant_sqrt; // Maybe we are inside the sphere
            }
            if (t < 0) {
                return std::nullopt; // Sphere is behind the ray
            }

            t /= a;
            return ray.origin + ray.direction * t;
        }
    };
}
