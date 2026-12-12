#pragma once

#include <algorithm>
#include <cmath>

// template<typename T>
// constexpr bool are_close(T a, T b, T atol, T rtol) noexcept {
//     if constexpr (std::integral<T>) {
//         return a == b;
//     } else {
//         const auto diff = std::abs(a - b);
//         const auto max_val = std::max(std::abs(a), std::abs(b));
//         return diff <= atol || diff <= (rtol * max_val);
//     }
// }
