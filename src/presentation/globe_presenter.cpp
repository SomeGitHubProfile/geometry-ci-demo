#include <geometry/presentation/globe/globe_presenter.hpp>

namespace {
    constexpr double rotation_speed{18};
    constexpr double rotation_sensitivity{0.5};
    constexpr double zoom_sensitivity{0.1};
}

geometry::presentation::globe::GlobePresenter::GlobePresenter(
    GlobeView& view,
    const application::globe::GlobeUseCase& use_case
) : view_{view}, use_case_{use_case} {
    view_.set_play_requested_handler(std::bind_front(&GlobePresenter::on_play_requested, this));
    view_.set_pause_requested_handler(std::bind_front(&GlobePresenter::on_pause_requested, this));
    view_.set_play_pause_requested_handler(std::bind_front(&GlobePresenter::on_play_pause_requested, this));
    view_.set_toggle_show_grid_requested_handler_(std::bind_front(&GlobePresenter::on_toggle_show_grid_requested, this));

    view_.set_camera_rotate_requested_handler(std::bind_front(&GlobePresenter::on_camera_rotate_requested, this));
    view_.set_camera_zoom_requested_handler(std::bind_front(&GlobePresenter::on_camera_zoom_requested, this));

    view_.set_detail_settings_change_requested_handler(std::bind_front(&GlobePresenter::on_detail_settings_change_requested, this));

    view_.set_animation_tick_handler(std::bind_front(&GlobePresenter::on_animation_tick, this));

    display_state();
}

geometry::presentation::globe::GlobePresenter::~GlobePresenter() {
    view_.set_play_requested_handler({});
    view_.set_pause_requested_handler({});
    view_.set_play_pause_requested_handler({});
    view_.set_toggle_show_grid_requested_handler_({});

    view_.set_camera_rotate_requested_handler({});
    view_.set_camera_zoom_requested_handler({});

    view_.set_detail_settings_change_requested_handler({});

    view_.set_animation_tick_handler({});
}

void geometry::presentation::globe::GlobePresenter::GlobePresenter::on_play_requested() {
    if (state_.playing) {
        return;
    }

    state_.playing = true;
    display_state();
}

void geometry::presentation::globe::GlobePresenter::GlobePresenter::on_pause_requested() {
    if (!state_.playing) {
        return;
    }

    state_.playing = false;
    display_state();
}

void geometry::presentation::globe::GlobePresenter::GlobePresenter::on_play_pause_requested() {
    state_.playing = !state_.playing;
    display_state();
}

void geometry::presentation::globe::GlobePresenter::on_toggle_show_grid_requested() {
    state_.show_grid = !state_.show_grid;
    display_state();
}

void geometry::presentation::globe::GlobePresenter::on_camera_rotate_requested(const double delta_x, const double delta_y) {
    if (!std::isfinite(delta_x) || !std::isfinite(delta_y)) {
        return;
    }

    state_.world.rotate_camera(delta_y * rotation_sensitivity, -delta_x * rotation_sensitivity);
    display_state();
}

void geometry::presentation::globe::GlobePresenter::on_camera_zoom_requested(const double wheel_steps) {
    if (!std::isfinite(wheel_steps)) {
        return;
    }

    state_.world.zoom_camera(std::exp(-wheel_steps * zoom_sensitivity));
    display_state();
}

void geometry::presentation::globe::GlobePresenter::on_detail_settings_change_requested(const GlobeDetailSettings& settings) {
    if (state_.detail_settings == settings) {
        return;
    }

    state_.detail_settings = settings;
    display_state();
}

void geometry::presentation::globe::GlobePresenter::on_animation_tick(double delta_seconds) {
    if (!state_.playing || !std::isfinite(delta_seconds) || delta_seconds <= 0) {
        return;
    }

    state_.world.rotate_camera(0, -delta_seconds * rotation_speed);
    display_state();
}

void geometry::presentation::globe::GlobePresenter::display_state() const {
    view_.display_state({
        .camera = {
            .pitch_degrees = state_.world.camera().pitch_degrees,
            .yaw_degrees = state_.world.camera().yaw_degrees,
            .distance = state_.world.camera().distance
        },
        .sphere = {
            .center = state_.world.sphere().center,
            .radius = state_.world.sphere().radius
        },
        .detail_settings = state_.detail_settings,
        .show_grid = state_.show_grid,
        .playing = state_.playing
    });
}
