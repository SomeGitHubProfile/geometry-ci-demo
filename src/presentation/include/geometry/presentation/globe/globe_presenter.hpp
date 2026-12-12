#pragma once

#include <geometry/presentation/globe/globe_view.hpp>
#include <geometry/application/globe/globe_use_case.hpp>
#include <geometry/presentation/globe/globe_state.hpp>

namespace geometry::presentation::globe {
    class GlobePresenter final {
        GlobeView& view_;
        const application::globe::GlobeUseCase& use_case_;

        GlobeState state_;

    public:
        explicit GlobePresenter(
            GlobeView& view,
            const application::globe::GlobeUseCase& use_case
        );

        GlobePresenter(const GlobePresenter&) = delete;
        GlobePresenter(GlobePresenter&&) = delete;

        GlobePresenter& operator=(const GlobePresenter&) = delete;
        GlobePresenter& operator=(GlobePresenter&&) = delete;

        ~GlobePresenter();

    private:
        void on_play_requested();
        void on_pause_requested();
        void on_play_pause_requested();
        void on_toggle_show_grid_requested();

        void on_camera_rotate_requested(double delta_x, double delta_y);
        void on_camera_zoom_requested(double wheel_steps);

        void on_detail_settings_change_requested(const GlobeDetailSettings& settings);

        void on_animation_tick(double delta_seconds);
        void display_state() const;
    };
}
