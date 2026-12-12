#include <geometry/ui/convex_hull_widget/convex_hull_widget.hpp>

#include <vector>

#include <QVBoxLayout>
#include <QPolygonF>
#include <QString>

#include <geometry/ui/convex_hull_widget/convex_hull_widget_descriptors.hpp>
#include <geometry/ui/utils/coordinate_plane_canvas.hpp>

using geometry::maths::types::Point2D;

class geometry::ui::convex_hull::ConvexHullCanvas final : public utils::coordinate_plane_canvas::CoordinatePlaneCanvas {
    static constexpr double pen_size = 2;
    std::vector<Point2D<>> hull_{};

public:
    explicit ConvexHullCanvas(QWidget* parent = nullptr) : CoordinatePlaneCanvas{parent} {}

private:
    void draw_hull(QPainter& painter) const {
        painter.save();
        painter.translate(scroll_offset_);

        QPolygonF polygon;
        for (const auto& [x, y] : hull_) {
            polygon << QPointF{x, y};
        }

        QPen pen{palette().highlight().color()};
        pen.setWidthF(pen_size);
        painter.setPen(pen);
        painter.setBrush(Qt::NoBrush);

        if (polygon.size() >= 3) {
            painter.drawPolygon(polygon);
        } else if (polygon.size() == 2) {
            painter.drawLine(polygon.at(0), polygon.at(1));
        }

        painter.restore();
    }

protected:
    void paint(QPaintEvent*) override {
        QPainter painter{this};
        set_up_drawing(painter);
        draw_background(painter);
        draw_grid(painter);
        draw_points(painter);
        draw_hull(painter);
        draw_active_point(painter);
        draw_active_point_tooltip(painter);
    }

public:
    void set_hull(std::span<const Point2D<>> hull) {
        hull_.assign(hull.begin(), hull.end());
        update();
    }
};

geometry::ui::convex_hull::ConvexHullWidget::ConvexHullWidget(QWidget* parent)
    : QWidget{parent}
    , canvas_{withName(new ConvexHullCanvas{this}, canvas_descriptor)}
    , compute_on_point_added_checkbox_{withName(
        new QCheckBox{"Dynamic computing", this},
        compute_on_point_added_checkbox_descriptor
    )}
    , status_label_{withName(new QLabel{this}, status_label_descriptor)}
{
    auto* root_layout = new QVBoxLayout{this};
    auto* controls_layout = new QHBoxLayout;
    auto* compute_button = withName(new QPushButton{QStringLiteral("Compute hull"), this}, compute_button_descriptor);
    auto* clear_button = withName(new QPushButton{QStringLiteral("Clear"), this}, clear_button_descriptor);

    controls_layout->addWidget(compute_button);
    controls_layout->addWidget(clear_button);
    controls_layout->addWidget(compute_on_point_added_checkbox_);
    controls_layout->addStretch();

    root_layout->addLayout(controls_layout);
    root_layout->addWidget(canvas_, 1);
    root_layout->addWidget(status_label_);

    canvas_->set_point_add_requested_handler(
        [this](const Point2D<>& point) {
            if (point_add_requested_handler_) {
                point_add_requested_handler_(point);
            }
        }
    );

    canvas_->set_point_move_requested_handler(
        [this](const size_t index, const Point2D<>& point) {
            if (point_move_requested_handler_) {
                point_move_requested_handler_(index, point);
            }
        }
    );

    canvas_->set_point_delete_requested_handler(
        [this](const size_t index) {
            if (point_delete_requested_handler_) {
                point_delete_requested_handler_(index);
            }
        }
    );

    connect(
        compute_button,
        &QPushButton::clicked,
        this,
        [this] {
            if (compute_requested_handler_) {
                compute_requested_handler_();
            }
        }
    );

    connect(
        clear_button,
        &QPushButton::clicked,
        this,
        [this] {
            if (clear_requested_handler_) {
                clear_requested_handler_();
            }
        }
    );

    connect(
        compute_on_point_added_checkbox_,
        &QCheckBox::clicked,
        this,
        [this] {
            if (toggle_compute_on_point_added_requested_handler_) {
                toggle_compute_on_point_added_requested_handler_();
            }
        }
    );
}

void geometry::ui::convex_hull::ConvexHullWidget::set_point_add_requested_handler(PointAddRequestedHandler handler) {
    point_add_requested_handler_ = std::move(handler);
}

void geometry::ui::convex_hull::ConvexHullWidget::set_point_move_requested_handler(PointMoveRequestedHandler handler) {
    point_move_requested_handler_ = handler;
}

void geometry::ui::convex_hull::ConvexHullWidget::set_point_delete_requested_handler(PointDeleteRequestedHandler handler) {
    point_delete_requested_handler_ = handler;
}

void geometry::ui::convex_hull::ConvexHullWidget::set_compute_requested_handler(ActionHandler handler) {
    compute_requested_handler_ = std::move(handler);
}

void geometry::ui::convex_hull::ConvexHullWidget::set_clear_requested_handler(ActionHandler handler) {
    clear_requested_handler_ = std::move(handler);
}

void geometry::ui::convex_hull::ConvexHullWidget::set_toggle_compute_on_point_added_requested_handler(ActionHandler handler) {
    toggle_compute_on_point_added_requested_handler_ = std::move(handler);
}

void geometry::ui::convex_hull::ConvexHullWidget::display_points(const std::span<const Point2D<>> points) {
    canvas_->set_points(points);
}

void geometry::ui::convex_hull::ConvexHullWidget::display_hull(const std::span<const Point2D<>> hull) {
    canvas_->set_hull(hull);
}

void geometry::ui::convex_hull::ConvexHullWidget::display_compute_on_point_added_state(const bool state) {
    compute_on_point_added_checkbox_->blockSignals(true);
    compute_on_point_added_checkbox_->setChecked(state);
    compute_on_point_added_checkbox_->blockSignals(false);
}

void geometry::ui::convex_hull::ConvexHullWidget::display_status(const std::string status) {
    status_label_->setText(
        QString::fromUtf8(
            status.data(),
            static_cast<qsizetype>(status.size())
        )
    );
}
