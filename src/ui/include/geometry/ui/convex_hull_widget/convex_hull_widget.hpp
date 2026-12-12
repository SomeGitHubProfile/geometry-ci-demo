#pragma once

#include <QCheckBox>

#include <geometry/presentation/convex_hull/convex_hull_view.hpp>

class QLabel;
class QPushButton;

namespace geometry::ui::convex_hull {
    class ConvexHullCanvas;

    class ConvexHullWidget final : public QWidget, public presentation::convex_hull::ConvexHullView {
        ConvexHullCanvas* canvas_{};
        QCheckBox* compute_on_point_added_checkbox_{};
        QLabel* status_label_{};

        PointAddRequestedHandler point_add_requested_handler_{};
        PointMoveRequestedHandler point_move_requested_handler_{};
        PointDeleteRequestedHandler point_delete_requested_handler_{};
        ActionHandler compute_requested_handler_{};
        ActionHandler clear_requested_handler_{};
        ActionHandler toggle_compute_on_point_added_requested_handler_{};
    public:
        explicit ConvexHullWidget(QWidget* parent = nullptr);

        void set_point_add_requested_handler(PointAddRequestedHandler handler) override;
        void set_point_move_requested_handler(PointMoveRequestedHandler handler) override;
        void set_point_delete_requested_handler(PointDeleteRequestedHandler handler) override;
        void set_compute_requested_handler(ActionHandler handler) override;
        void set_clear_requested_handler(ActionHandler handler) override;
        void set_toggle_compute_on_point_added_requested_handler(ActionHandler handler) override;

        void display_points(std::span<const maths::types::Point2D<>> points) override;
        void display_hull(std::span<const maths::types::Point2D<>> hull) override;
        void display_compute_on_point_added_state(bool state) override;
        void display_status(std::string status) override;
    };
}
