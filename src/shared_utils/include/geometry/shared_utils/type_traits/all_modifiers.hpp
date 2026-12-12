#pragma once

#include <type_traits>

#include <geometry/shared_utils/type_traits/flat_tuple.hpp>

namespace geometry::shared_utils {
    template<typename T>
    struct AllModifiers final {
        using t = T;

        using clean = std::remove_cvref_t<T>;
        using lref = std::add_lvalue_reference_t<clean>;
        using rref = std::add_rvalue_reference_t<clean>;

        using c = std::add_const_t<clean>;
        using c_lref = std::add_lvalue_reference_t<c>;
        using c_rref = std::add_rvalue_reference_t<c>;

        using v = std::add_volatile_t<clean>;
        using v_lref = std::add_lvalue_reference_t<v>;
        using v_rref = std::add_rvalue_reference_t<v>;

        using cv = std::add_const_t<v>;
        using cv_lref = std::add_lvalue_reference_t<cv>;
        using cv_rref = std::add_rvalue_reference_t<cv>;

        struct without_volatile final {
            using only_lref = std::tuple<lref, c_lref>;

            using without_lref = std::tuple<clean, rref, c, c_rref>;
            using without_rref = std::tuple<clean, lref, c, c_lref>;

            using all = std::tuple<clean, lref, rref, c, c_lref, c_rref>;
        };

        using only_lref = flat_tuple<typename without_volatile::only_lref, v_lref, cv_lref>;

        using without_lref = std::tuple<typename without_volatile::without_lref, v, v_rref, cv, cv_rref>;
        using without_rref = std::tuple<typename without_volatile::without_rref, v, v_lref, cv, cv_lref>;

        using all = std::tuple<typename without_volatile::all, v, v_lref, v_rref, cv, cv_lref, cv_rref>;
    };
}
