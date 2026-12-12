#pragma once

namespace geometry::shared_utils {
    template<template<typename...> typename Template, typename... Params>
    struct BindTemplateParams {
        template<typename... RemainingParams>
        using type = Template<Params..., RemainingParams...>;
    };

    template<template<typename...> typename Template, typename... Params>
    using BindTemplateParams_t = BindTemplateParams<Template, Params...>::type;
}
