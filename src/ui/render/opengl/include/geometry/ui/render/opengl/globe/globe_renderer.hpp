#pragma once

#include <geometry/ui/render/opengl/globe/passes/surface_pass.hpp>
#include <geometry/ui/render/opengl/globe/passes/grid_pass.hpp>
#include <geometry/ui/render/globe/frame_state.hpp>

namespace geometry::ui::render::opengl::globe {
    class GlobeRendererGL final {
        static constexpr backend::globe::ProjectionConfig projection_config{backend::globe::ProjectionConfig::get_opengl_config()};

        QOpenGLFunctions_3_2_Core* functions_{};
        passes::SurfacePass surface_pass_{};
        passes::GridPass grid_pass_{};
        backend::globe::Perspective perspective_;
        bool initialized{false};

    public:
        GlobeRendererGL() = default;

        GlobeRendererGL(const GlobeRendererGL&) = delete;
        GlobeRendererGL(GlobeRendererGL&&) = delete;

        GlobeRendererGL& operator=(const GlobeRendererGL&) = delete;
        GlobeRendererGL& operator=(GlobeRendererGL&&) = delete;

        ~GlobeRendererGL() = default;

        [[nodiscard]] bool initialize();
        void render(const FrameState& frame_state, float aspect_ratio);
        void release() noexcept;
    };
}
