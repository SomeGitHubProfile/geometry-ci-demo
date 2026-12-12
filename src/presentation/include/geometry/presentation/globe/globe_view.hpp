#pragma once

#include <functional>

#include <geometry/presentation/globe/globe_detail_settings.hpp>
#include <geometry/presentation/globe/globe_view_model.hpp>

namespace geometry::presentation::globe {
    class GlobeView {
    public:
        using CameraRotateRequestedHandler = std::function<void(double, double)>;
        using CameraZoomRequestedHandler = std::function<void(double)>;

        using DetailSettingsChangeRequestedHandler = std::function<void(const GlobeDetailSettings&)>;

        using AnimationTickHandler = std::function<void(double)>;
        using ActionHandler = std::function<void()>;

        virtual ~GlobeView() = default;

        virtual void set_play_requested_handler(ActionHandler handler) = 0;
        virtual void set_pause_requested_handler(ActionHandler handler) = 0;
        virtual void set_play_pause_requested_handler(ActionHandler handler) = 0;
        virtual void set_toggle_show_grid_requested_handler_(ActionHandler handler) = 0;

        virtual void set_camera_rotate_requested_handler(CameraRotateRequestedHandler handler) = 0;
        virtual void set_camera_zoom_requested_handler(CameraZoomRequestedHandler handler) = 0;

        virtual void set_detail_settings_change_requested_handler(DetailSettingsChangeRequestedHandler handler) = 0;

        virtual void set_animation_tick_handler(AnimationTickHandler handler) = 0;
        virtual void display_state(const GlobeViewModel& state) = 0;
    };
}
