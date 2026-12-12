#pragma once

#include <QCheckBox>
#include <QTimer>
#include <QElapsedTimer>

#include <geometry/presentation/globe/globe_view.hpp>

class QPushButton;
class QSpinBox;

namespace geometry::ui::render {
    template<std::derived_from<QWidget> BaseWidget, typename BaseRender>
    class RenderPtr;

    namespace globe {
        class GlobeRenderer;
    }
}

namespace geometry::ui::globe {
    class GlobeWidget final : public QWidget, public presentation::globe::GlobeView {
        std::unique_ptr<render::RenderPtr<QWidget, render::globe::GlobeRenderer>> renderer_;

        QPushButton* play_button_{};
        QPushButton* pause_button_{};
        QPushButton* play_pause_button_{};
        QCheckBox* show_grid_checkbox{};

        QSpinBox* sphere_parallels_spin_box_{};
        QSpinBox* sphere_meridians_spin_box_{};
        QSpinBox* grid_parallels_spin_box_{};
        QSpinBox* grid_meridians_spin_box_{};

        QTimer animation_timer_{};
        QElapsedTimer elapsed_timer_{};

        ActionHandler play_requested_handler_{};
        ActionHandler pause_requested_handler_{};
        ActionHandler play_pause_requested_handler_{};
        ActionHandler toggle_show_grid_requested_handler_{};

        CameraRotateRequestedHandler camera_rotate_requested_handler_{};
        CameraZoomRequestedHandler camera_zoom_requested_handler_{};

        DetailSettingsChangeRequestedHandler detail_settings_change_requested_handler_{};

        AnimationTickHandler animation_tick_handler_{};

        QPointF last_mouse_position_;

        // double yaw_degrees_{};
        // double pitch_degrees_{};
        // double camera_distance_{3.5};

        bool dragging_{false};

    public:
        explicit GlobeWidget(QWidget* parent = nullptr);

    private:
        void display_toolbar_state(const presentation::globe::GlobeViewModel& state);
        void render(const presentation::globe::GlobeViewModel& state) const;

        void handle_detail_changed() const;
        void handle_animation_timeout();

        void update_animation_timer(bool playing);

        bool on_mouse_press(const QMouseEvent* event);
        bool on_mouse_move(const QMouseEvent* event);
        bool on_mouse_release(const QMouseEvent* event);
        bool on_mouse_wheel(const QWheelEvent* event) const;

        bool eventFilter(QObject* watched, QEvent* event) override;

    public:
        void set_play_requested_handler(ActionHandler handler) override;
        void set_pause_requested_handler(ActionHandler handler) override;
        void set_play_pause_requested_handler(ActionHandler handler) override;
        void set_toggle_show_grid_requested_handler_(ActionHandler handler) override;

        void set_camera_rotate_requested_handler(CameraRotateRequestedHandler handler) override;
        void set_camera_zoom_requested_handler(CameraZoomRequestedHandler handler) override;

        void set_detail_settings_change_requested_handler(DetailSettingsChangeRequestedHandler handler) override;

        void set_animation_tick_handler(AnimationTickHandler handler) override;
        void display_state(const presentation::globe::GlobeViewModel& state) override;
    };
}
