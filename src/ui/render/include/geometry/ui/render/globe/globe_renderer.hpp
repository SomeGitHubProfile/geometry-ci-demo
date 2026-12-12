#pragma once

#include <geometry/ui/render/globe/frame_state.hpp>
#include <geometry/ui/render/render_ptr.hpp>

namespace geometry::ui::render::globe {
    class GlobeRenderer {
    public:
        virtual ~GlobeRenderer() = default;

        virtual void set_frame(FrameState) = 0;
        virtual void request_update() = 0;
    };

    [[nodiscard]] UQWRenderPtr<GlobeRenderer> create_globe_renderer();
}
