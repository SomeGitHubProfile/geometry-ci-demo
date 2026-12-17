#pragma once

#include <geometry/presentation/orientation_predicate/orientation_predicate_view.hpp>

#include <QWidget>

#include <array>
#include <functional>

class QCheckBox;
class QFrame;
class QLabel;
class QLineEdit;

namespace geometry::ui::orientation_predicate {
    class OrientationPredicateCanvas final : public QWidget, public presentation::orientation_predicate::OrientationPredicateView {
        class CanvasSurface;

        struct Handlers {
            PointAddedHandler add_point;
            PointRemovedHandler remove_point;
            PointMovedHandler move_point;
            BooleanChangedHandler online_recalculation_changed;
            BooleanChangedHandler infinite_precision_changed;
            YInputChangedHandler y_input_changed;
        };

        presentation::orientation_predicate::OrientationPredicateViewState state_;
        Handlers handlers_;

        CanvasSurface* surface_{};
        QCheckBox* online_recalculation_check_{};
        QCheckBox* infinite_precision_check_{};
        std::array<QLineEdit*, 3> y_inputs_{};
        std::array<QLabel*, 3> y_input_labels_{};

        QLabel* last_event_label_{};
        QLabel* double_state_label_{};
        QLabel* infinite_state_label_{};
        QFrame* double_separator_{};
        QFrame* infinite_separator_{};

    public:
        explicit OrientationPredicateCanvas(QWidget* parent = nullptr);
        ~OrientationPredicateCanvas() override = default;

        void set_handler_add_point(PointAddedHandler handler) override;
        void set_handler_remove_point(PointRemovedHandler handler) override;
        void set_handler_move_point(PointMovedHandler handler) override;
        void set_handler_online_recalculation_changed(BooleanChangedHandler handler) override;
        void set_handler_infinite_precision_changed(BooleanChangedHandler handler) override;
        void set_handler_y_input_changed(YInputChangedHandler handler) override;

        void draw(const presentation::orientation_predicate::OrientationPredicateViewState& state) override;
    };
}
