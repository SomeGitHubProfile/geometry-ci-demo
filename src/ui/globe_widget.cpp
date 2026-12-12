#include <geometry/ui/globe_widget/globe_widget.hpp>

#include <QVBoxLayout>
#include <QFormLayout>
#include <QMouseEvent>
#include <QWheelEvent>

#include <geometry/ui/render/render_ptr.hpp>
#include <geometry/ui/render/globe/globe_renderer.hpp>
#include <geometry/ui/globe_widget/globe_widget_descriptors.hpp>

namespace {
    constexpr double kDegreesPerWheelStep = 15;
    constexpr double kEighthsOfDegree = 8;
    constexpr double kAngleDeltaPerStepInverse = 1 / (kDegreesPerWheelStep * kEighthsOfDegree);
    constexpr double kPixelsPerWheelStepInverse = 1. / 40;

    template <typename Class, IsBoundedNumeric Field>
    constexpr void set_spin_box_range(QSpinBox* spin_box, Field Class::*) {
        const auto [min, max] = get_bounds_pair<Field>(); // TODO: switch to constexpr once the compiler actually implements the c++26 standard
        spin_box->setRange(static_cast<int>(min), static_cast<int>(max));
    }
}

geometry::ui::globe::GlobeWidget::GlobeWidget(QWidget* parent)
    : QWidget{parent}
    , renderer_{render::globe::create_globe_renderer()}
    , play_button_{withName(new QPushButton{QStringLiteral("Play"), this}, play_button_descriptor)}
    , pause_button_{withName(new QPushButton{QStringLiteral("Pause"), this}, pause_button_descriptor)}
    , play_pause_button_{withName(new QPushButton{QStringLiteral("Play/pause"), this}, play_pause_button_descriptor)}
    , show_grid_checkbox{withName(new QCheckBox{"Show grid", this}, show_grid_checkbox_descriptor)}
    , sphere_parallels_spin_box_{withName(new QSpinBox{this}, sphere_parallels_spin_box_descriptor)}
    , sphere_meridians_spin_box_{withName(new QSpinBox{this}, sphere_meridians_spin_box_descriptor)}
    , grid_parallels_spin_box_{withName(new QSpinBox{this}, grid_parallels_spin_box_descriptor)}
    , grid_meridians_spin_box_{withName(new QSpinBox{this}, grid_meridians_spin_box_descriptor)}
{
    renderer_->widget()->setMouseTracking(true);
    renderer_->widget()->installEventFilter(this);

    auto* root_layout = new QVBoxLayout{this};
    auto* controls_layout = new QHBoxLayout;
    auto* detail_layout = new QFormLayout;

    set_spin_box_range(sphere_parallels_spin_box_, &presentation::globe::SphereDetailSettings::parallels);
    set_spin_box_range(sphere_meridians_spin_box_, &presentation::globe::SphereDetailSettings::meridians);
    set_spin_box_range(grid_parallels_spin_box_, &presentation::globe::GridDetailSettings::parallels);
    set_spin_box_range(grid_meridians_spin_box_, &presentation::globe::GridDetailSettings::meridians);

    controls_layout->addWidget(play_button_);
    controls_layout->addWidget(pause_button_);
    controls_layout->addWidget(play_pause_button_);
    controls_layout->addWidget(show_grid_checkbox);
    controls_layout->addStretch();

    detail_layout->addRow(QStringLiteral("Number of sphere parallels"), sphere_parallels_spin_box_);
    detail_layout->addRow(QStringLiteral("Number of sphere meridians"), sphere_meridians_spin_box_);
    detail_layout->addRow(QStringLiteral("Number of grid parallels"), grid_parallels_spin_box_);
    detail_layout->addRow(QStringLiteral("Number of grid meridians"), grid_meridians_spin_box_);

    root_layout->addLayout(controls_layout);
    root_layout->addLayout(detail_layout);
    root_layout->addWidget(renderer_->widget(), 1);

    pause_button_->setEnabled(false);

    animation_timer_.setInterval(16);
    animation_timer_.setTimerType(Qt::PreciseTimer);

    connect(
        play_button_,
        &QPushButton::clicked,
        this,
        [this] {
            if (play_requested_handler_) {
                play_requested_handler_();
            }
        }
    );

    connect(
        pause_button_,
        &QPushButton::clicked,
        this,
        [this] {
            if (pause_requested_handler_) {
                pause_requested_handler_();
            }
        }
    );

    connect(
        play_pause_button_,
        &QPushButton::clicked,
        this,
        [this] {
            if (play_pause_requested_handler_) {
                play_pause_requested_handler_();
            }
        }
    );

    connect(
        show_grid_checkbox,
        &QCheckBox::clicked,
        this,
        [this] {
            if (toggle_show_grid_requested_handler_) {
                toggle_show_grid_requested_handler_();
            }
        }
    );

    const auto detail_changed = [this](int) {
        handle_detail_changed();
    };

    connect(
        sphere_parallels_spin_box_,
        &QSpinBox::valueChanged,
        this,
        detail_changed
    );

    connect(
        sphere_meridians_spin_box_,
        &QSpinBox::valueChanged,
        this,
        detail_changed
    );

    connect(
        grid_parallels_spin_box_,
        &QSpinBox::valueChanged,
        this,
        detail_changed
    );

    connect(
        grid_meridians_spin_box_,
        &QSpinBox::valueChanged,
        this,
        detail_changed
    );

    connect(
        &animation_timer_,
        &QTimer::timeout,
        this,
        [this] {
            handle_animation_timeout();
        }
    );
}

void geometry::ui::globe::GlobeWidget::display_toolbar_state(const presentation::globe::GlobeViewModel& state) {
    play_button_->setEnabled(!state.playing);
    pause_button_->setEnabled(state.playing);

    const QSignalBlocker show_grid_checkbox_blocker{show_grid_checkbox};
    const QSignalBlocker sphere_parallels_spin_box_blocker{sphere_parallels_spin_box_};
    const QSignalBlocker sphere_meridians_spin_box_blocker{sphere_meridians_spin_box_};
    const QSignalBlocker grid_parallels_spin_box_blocker{grid_parallels_spin_box_};
    const QSignalBlocker grid_meridians_spin_box_blocker{grid_meridians_spin_box_};

    show_grid_checkbox->setChecked(state.show_grid);
    sphere_parallels_spin_box_->setValue(state.detail_settings.sphere_detail_settings.parallels);
    sphere_meridians_spin_box_->setValue(state.detail_settings.sphere_detail_settings.meridians);
    grid_parallels_spin_box_->setValue(state.detail_settings.grid_detail_settings.parallels);
    grid_meridians_spin_box_->setValue(state.detail_settings.grid_detail_settings.meridians);

    update_animation_timer(state.playing);
}

void geometry::ui::globe::GlobeWidget::render(const presentation::globe::GlobeViewModel& state) const {
    renderer_->render()->set_frame( {
        .sphere = {
            .center = {
                static_cast<float>(state.sphere.center.x),
                static_cast<float>(state.sphere.center.y),
                static_cast<float>(state.sphere.center.z)
            },
            .radius = static_cast<float>(state.sphere.radius)
        },
        .globe_detail = {
            .sphere = {
                .parallels = static_cast<uint32_t>(state.detail_settings.sphere_detail_settings.parallels),
                .meridians = static_cast<uint32_t>(state.detail_settings.sphere_detail_settings.meridians)
            },
            .grid = {
                .parallels = static_cast<uint32_t>(state.detail_settings.grid_detail_settings.parallels),
                .meridians = static_cast<uint32_t>(state.detail_settings.grid_detail_settings.meridians),
                .line_segments = static_cast<uint32_t>(state.detail_settings.grid_detail_settings.line_segments),
                .elevation_scale = static_cast<float>(state.detail_settings.grid_detail_settings.elevation_scale)
            }
        },
        .camera = {
            .pitch_degrees = static_cast<float>(state.camera.pitch_degrees),
            .yaw_degrees = static_cast<float>(state.camera.yaw_degrees),
            .distance = static_cast<float>(state.camera.distance),
        },
        .fov = {
            .vertical_angle = 42.f,
            .near_plane = 0.1f,
            .far_plane = 100.f
        },
        .show_grid = state.show_grid
    });
    renderer_->render()->request_update();
}

void geometry::ui::globe::GlobeWidget::handle_detail_changed() const {
    if (!detail_settings_change_requested_handler_) {
        return;
    }

    detail_settings_change_requested_handler_({
        .sphere_detail_settings = {
            .parallels = static_cast<unsigned int>(sphere_parallels_spin_box_->value()),
            .meridians = static_cast<unsigned int>(sphere_meridians_spin_box_->value())
        },
        .grid_detail_settings = {
            .parallels = static_cast<unsigned int>(grid_parallels_spin_box_->value()),
            .meridians = static_cast<unsigned int>(grid_meridians_spin_box_->value())
        }
    });
}

void geometry::ui::globe::GlobeWidget::handle_animation_timeout() {
    if (!animation_tick_handler_ || !elapsed_timer_.isValid()) {
        return;
    }

    const auto elapsed_nanoseconds = elapsed_timer_.nsecsElapsed();
    elapsed_timer_.restart();
    if (elapsed_nanoseconds <= 0) {
        return;
    }

    const auto delta_seconds = static_cast<double>(elapsed_nanoseconds) / 1'000'000'000.0;
    animation_tick_handler_(delta_seconds);
}

void geometry::ui::globe::GlobeWidget::update_animation_timer(const bool playing) {
    if (playing && !animation_timer_.isActive()) {
        elapsed_timer_.start();
        animation_timer_.start();
        return;
    }

    if (!playing && animation_timer_.isActive()) {
        animation_timer_.stop();
        elapsed_timer_.invalidate();
    }
}

bool geometry::ui::globe::GlobeWidget::on_mouse_press(const QMouseEvent* event) {
    if (event->button() != Qt::LeftButton) {
        return false;
    }

    dragging_ = true;
    last_mouse_position_ = event->position();
    return true;
}

bool geometry::ui::globe::GlobeWidget::on_mouse_move(const QMouseEvent* event) {
    if (!dragging_ || !event->buttons().testFlag(Qt::LeftButton)) {
        return false;
    }

    const QPointF delta = event->position() - last_mouse_position_;
    last_mouse_position_ = event->position();
    if (camera_rotate_requested_handler_) {
        camera_rotate_requested_handler_(delta.x(), delta.y());
    }
    return true;
}

bool geometry::ui::globe::GlobeWidget::on_mouse_release(const QMouseEvent* event) {
    if (!dragging_ || event->button() != Qt::LeftButton) {
        return false;
    }

    dragging_ = false;
    return true;
}

bool geometry::ui::globe::GlobeWidget::on_mouse_wheel(const QWheelEvent* event) const {
    double wheel_steps = static_cast<double>(event->angleDelta().y()) * kAngleDeltaPerStepInverse;

    if (wheel_steps == 0) {
        wheel_steps = static_cast<double>(event->pixelDelta().y()) * kPixelsPerWheelStepInverse ;
    }

    if (wheel_steps != 0.0 && camera_zoom_requested_handler_) {
        camera_zoom_requested_handler_(wheel_steps);
    }
    return true;
}

bool geometry::ui::globe::GlobeWidget::eventFilter(QObject* watched, QEvent* event) {
    if (watched != renderer_->widget()) {
        return QObject::eventFilter(watched, event);
    }

    switch (event->type()) {
        case QEvent::MouseButtonPress:
            return on_mouse_press(dynamic_cast<QMouseEvent*>(event));
        case QEvent::MouseMove:
            return on_mouse_move(dynamic_cast<QMouseEvent*>(event));
        case QEvent::MouseButtonRelease:
            return on_mouse_release(dynamic_cast<QMouseEvent*>(event));
        case QEvent::Wheel:
            return on_mouse_wheel(dynamic_cast<QWheelEvent*>(event));
        default:
            break;
    }
    return QObject::eventFilter(watched, event);
}

void geometry::ui::globe::GlobeWidget::set_play_requested_handler(ActionHandler handler) {
    play_requested_handler_ = std::move(handler);
}

void geometry::ui::globe::GlobeWidget::set_pause_requested_handler(ActionHandler handler) {
    pause_requested_handler_ = std::move(handler);
}

void geometry::ui::globe::GlobeWidget::set_play_pause_requested_handler(ActionHandler handler) {
    play_pause_requested_handler_ = std::move(handler);
}

void geometry::ui::globe::GlobeWidget::set_toggle_show_grid_requested_handler_(ActionHandler handler) {
    toggle_show_grid_requested_handler_ = std::move(handler);
}

void geometry::ui::globe::GlobeWidget::set_camera_rotate_requested_handler(CameraRotateRequestedHandler handler) {
    camera_rotate_requested_handler_ = std::move(handler);
}

void geometry::ui::globe::GlobeWidget::set_camera_zoom_requested_handler(CameraZoomRequestedHandler handler) {
    camera_zoom_requested_handler_ = std::move(handler);
}

void geometry::ui::globe::GlobeWidget::set_detail_settings_change_requested_handler(DetailSettingsChangeRequestedHandler handler) {
    detail_settings_change_requested_handler_ = std::move(handler);
}

void geometry::ui::globe::GlobeWidget::set_animation_tick_handler(AnimationTickHandler handler) {
    animation_tick_handler_ = std::move(handler);
}

void geometry::ui::globe::GlobeWidget::display_state(const presentation::globe::GlobeViewModel& state) {
    display_toolbar_state(state);
    render(state);
}
