#pragma once

#include <cstddef>
#include <numeric>
#include <stdexcept>

namespace geometry::ui::render::opengl::utils {
    [[nodiscard]] constexpr int checked_size_t_to_int(std::size_t value, const char* error_msg) {
        if (!std::in_range<int>(value)) {
            throw std::length_error{error_msg};
        }
        return static_cast<int>(value);
    }

    [[nodiscard]] constexpr int checked_buffer_size(std::size_t element_count, std::size_t element_size) {
        const std::size_t total_bytes = std::mul_sat(element_count, element_size);
        return checked_size_t_to_int(total_bytes, "OpenGL buffer exceeds supported size");
    }

    [[nodiscard]] constexpr int checked_draw_count(std::size_t count) {
        return checked_size_t_to_int(count, "OpenGL draw count exceeds GLsizei range");
    }
}
