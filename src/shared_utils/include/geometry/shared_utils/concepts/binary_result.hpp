#pragma once

#include <functional>

namespace geometry::shared_utils {
    template<typename T, typename U, auto F>
    using BinaryResultOf = decltype(F(std::declval<T>(), std::declval<U>()));

    template<typename T, typename U>
    using AdditionResultOf = BinaryResultOf<T, U, std::plus{}>;

    template<typename T, typename U>
    using SubtractionResultOf = BinaryResultOf<T, U, std::minus{}>;

    template<typename T, typename U>
    using MultiplicationResultOf = BinaryResultOf<T, U, std::multiplies{}>;

    template<typename T, typename U>
    using DivisionResultOf = BinaryResultOf<T, U, std::divides{}>;
}
