#pragma once

#include <concepts>

namespace geometry::shared_utils {
    template<typename T>
    concept Clean = std::same_as<std::remove_cvref_t<T>, T>;
}
