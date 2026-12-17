#include <geometry/ui/orientation_predicate_widget/orientation_predicate_canvas.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>
#include <utility>

#include <QCheckBox>
#include <QColor>
#include <QFont>
#include <QFontMetrics>
#include <QLabel>
#include <QLineF>
#include <QLineEdit>
#include <QPainter>
#include <QPen>
#include <QPolygonF>
#include <QSignalBlocker>
#include <QVBoxLayout>
#include <QWheelEvent>

namespace geometry::ui::orientation_predicate {
namespace {

using presentation::orientation_predicate::CanvasPoint;
using presentation::orientation_predicate::OrientationPredicateViewState;
using presentation::orientation_predicate::OrientationSide;

constexpr double point_hit_radius = 12.0;
constexpr double minimum_pixels_per_world_unit = 1.0e-6;
constexpr double maximum_pixels_per_world_unit = 1.0e7;

[[nodiscard]] QString as_qstring(const std::string& text) {
    return QString::fromStdString(text);
}

[[nodiscard]] double cross_product(QPointF begin, QPointF end, QPointF point) noexcept {
    const QPointF direction = end - begin;
    const QPointF offset = point - begin;
    return direction.x() * offset.y() - direction.y() * offset.x();
}

[[nodiscard]] double nice_grid_step(double pixels_per_world_unit) noexcept {
    const double ideal_step = 72.0 / std::max(pixels_per_world_unit, minimum_pixels_per_world_unit);
    const double exponent = std::floor(std::log10(ideal_step));
    const double power = std::pow(10.0, exponent);
    const double normalized = ideal_step / power;

    double multiplier = 10.0;
    if (normalized < 1.5) {
        multiplier = 1.0;
    } else if (normalized < 3.5) {
        multiplier = 2.0;
    } else if (normalized < 7.5) {
        multiplier = 5.0;
    }

    return multiplier * power;
}

[[nodiscard]] QColor point_color(OrientationSide side) noexcept {
    switch (side) {
        case OrientationSide::Left:
            return QColor{34, 170, 84};
        case OrientationSide::Right:
            return QColor{220, 55, 55};
        case OrientationSide::OnLine:
            return QColor{235, 190, 35};
    }
    return QColor{235, 190, 35};
}

[[nodiscard]] QString side_letter(OrientationSide side) {
    switch (side) {
        case OrientationSide::Left:
            return "L";
        case OrientationSide::Right:
            return "R";
        case OrientationSide::OnLine:
            return "N";
    }
    return "N";
}

[[nodiscard]] QPolygonF clip_rectangle_by_half_plane(
    const QRectF& rectangle,
    QPointF line_begin,
    QPointF line_end,
    bool world_left
) {
    QPolygonF input{
        rectangle.topLeft(),
        rectangle.topRight(),
        rectangle.bottomRight(),
        rectangle.bottomLeft()
    };

    QPolygonF output;
    if (input.isEmpty()) {
        return output;
    }

    const auto is_inside = [line_begin, line_end, world_left](QPointF point) {
        // The screen Y axis points down, so screen-space cross-product sign is inverted.
        const double value = cross_product(line_begin, line_end, point);
        return world_left ? value <= 0.0 : value >= 0.0;
    };

    QPointF previous = input.back();
    bool previous_inside = is_inside(previous);

    for (const QPointF current : input) {
        const bool current_inside = is_inside(current);

        if (current_inside != previous_inside) {
            const double previous_value = cross_product(line_begin, line_end, previous);
            const double current_value = cross_product(line_begin, line_end, current);
            const double denominator = previous_value - current_value;

            if (denominator != 0.0) {
                const double ratio = previous_value / denominator;
                output.push_back(previous + (current - previous) * ratio);
            }
        }

        if (current_inside) {
            output.push_back(current);
        }

        previous = current;
        previous_inside = current_inside;
    }

    return output;
}

}

class OrientationPredicateCanvas::CanvasSurface final : public QWidget {
private:
    OrientationPredicateCanvas& owner_;
    QPointF camera_center_{};
    double pixels_per_world_unit_{90.0};

    std::optional<std::size_t> dragged_point_;
    std::optional<std::size_t> hovered_point_;
    QPointF drag_start_mouse_world_;
    QPointF drag_start_point_world_;
    QPointF hover_position_;

public:
    explicit CanvasSurface(OrientationPredicateCanvas& owner, QWidget* parent)
        : QWidget(parent), owner_(owner) {
        setMinimumSize(320, 240);
        setMouseTracking(true);
        setFocusPolicy(Qt::StrongFocus);
        setCursor(Qt::CrossCursor);
    }

    void state_changed(bool refit) {
        if (refit) {
            fit_to_points();
        }
        if (hovered_point_ && !owner_.state_.points[*hovered_point_]) {
            hovered_point_.reset();
        }
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.fillRect(rect(), QColor{249, 250, 252});

        const auto& points = owner_.state_.points;
        if (points[0] && points[1]) {
            const QPointF begin = world_to_screen(points[0]->relative_position);
            const QPointF end = world_to_screen(points[1]->relative_position);
            draw_half_planes(painter, begin, end);
        }

        draw_grid(painter);

        if (points[0] && points[1]) {
            const QPointF begin = world_to_screen(points[0]->relative_position);
            const QPointF end = world_to_screen(points[1]->relative_position);
            draw_segment(painter, begin, end);
        }

        for (std::size_t i = 0; i < points.size(); ++i) {
            if (points[i]) {
                draw_point(painter, i, world_to_screen(points[i]->relative_position));
            }
        }

        draw_legend(painter);
        if (hovered_point_ && points[*hovered_point_]) {
            draw_hover_tooltip(painter, *hovered_point_);
        }
    }

    void mousePressEvent(QMouseEvent* event) override {
        const QPointF position = event->position();
        const std::optional<std::size_t> hit = hit_test(position);

        if (event->button() == Qt::RightButton) {
            if (hit && owner_.handlers_.remove_point) {
                owner_.handlers_.remove_point(*hit);
            }
            event->accept();
            return;
        }

        if (event->button() != Qt::LeftButton) {
            QWidget::mousePressEvent(event);
            return;
        }

        if (hit) {
            dragged_point_ = hit;
            drag_start_mouse_world_ = screen_to_world(position);
            drag_start_point_world_ = to_qpoint(owner_.state_.points[*hit]->relative_position);
            hovered_point_ = hit;
            hover_position_ = position;
            setCursor(Qt::ClosedHandCursor);
        } else if (point_count() < 3 && owner_.handlers_.add_point) {
            owner_.handlers_.add_point(to_canvas_point(screen_to_world(position)));
        }

        event->accept();
        update();
    }

    void mouseMoveEvent(QMouseEvent* event) override {
        const QPointF position = event->position();
        hover_position_ = position;

        if (dragged_point_) {
            const QPointF current_world = screen_to_world(position);
            const QPointF movement = current_world - drag_start_mouse_world_;
            const QPointF new_point = drag_start_point_world_ + movement;

            if (owner_.handlers_.move_point) {
                owner_.handlers_.move_point(*dragged_point_, to_canvas_point(new_point));
            }
            hovered_point_ = dragged_point_;
            update();
            event->accept();
            return;
        }

        const std::optional<std::size_t> next_hovered = hit_test(position);
        if (next_hovered != hovered_point_) {
            hovered_point_ = next_hovered;
            setCursor(hovered_point_ ? Qt::OpenHandCursor : Qt::CrossCursor);
            update();
        } else if (hovered_point_) {
            update();
        }

        event->accept();
    }

    void mouseReleaseEvent(QMouseEvent* event) override {
        if (event->button() == Qt::LeftButton) {
            dragged_point_.reset();
            setCursor(hovered_point_ ? Qt::OpenHandCursor : Qt::CrossCursor);
            update();
            event->accept();
            return;
        }
        QWidget::mouseReleaseEvent(event);
    }

    void wheelEvent(QWheelEvent* event) override {
        const QPointF cursor = event->position();
        const QPointF world_before_zoom = screen_to_world(cursor);
        const double factor = std::pow(1.0015, static_cast<double>(event->angleDelta().y()));

        pixels_per_world_unit_ = std::clamp(
            pixels_per_world_unit_ * factor,
            minimum_pixels_per_world_unit,
            maximum_pixels_per_world_unit
        );

        const QPointF world_after_zoom = screen_to_world(cursor);
        camera_center_ += world_before_zoom - world_after_zoom;
        update();
        event->accept();
    }

    void leaveEvent(QEvent* event) override {
        if (!dragged_point_) {
            hovered_point_.reset();
            update();
        }
        QWidget::leaveEvent(event);
    }

private:
    [[nodiscard]] std::size_t point_count() const noexcept {
        return static_cast<std::size_t>(std::ranges::count_if(
            owner_.state_.points,
            [](const auto& point) { return point.has_value(); }
        ));
    }

    [[nodiscard]] static QPointF to_qpoint(CanvasPoint point) noexcept {
        return {point.x, point.y};
    }

    [[nodiscard]] static CanvasPoint to_canvas_point(QPointF point) noexcept {
        return {.x = point.x(), .y = point.y()};
    }

    [[nodiscard]] QPointF world_to_screen(CanvasPoint point) const noexcept {
        return {
            static_cast<double>(width()) / 2.0 + (point.x - camera_center_.x()) * pixels_per_world_unit_,
            static_cast<double>(height()) / 2.0 - (point.y - camera_center_.y()) * pixels_per_world_unit_
        };
    }

    [[nodiscard]] QPointF screen_to_world(QPointF point) const noexcept {
        return {
            camera_center_.x() + (point.x() - static_cast<double>(width()) / 2.0) / pixels_per_world_unit_,
            camera_center_.y() - (point.y() - static_cast<double>(height()) / 2.0) / pixels_per_world_unit_
        };
    }

    [[nodiscard]] std::optional<std::size_t> hit_test(QPointF screen_position) const noexcept {
        std::optional<std::size_t> closest;
        double closest_distance = point_hit_radius;

        for (std::size_t i = 0; i < owner_.state_.points.size(); ++i) {
            if (!owner_.state_.points[i]) {
                continue;
            }

            const QPointF point_position = world_to_screen(owner_.state_.points[i]->relative_position);
            const double distance = std::hypot(
                point_position.x() - screen_position.x(),
                point_position.y() - screen_position.y()
            );

            if (distance <= closest_distance) {
                closest_distance = distance;
                closest = i;
            }
        }

        return closest;
    }

    void fit_to_points() {
        bool has_point = false;
        double minimum_x = std::numeric_limits<double>::max();
        double maximum_x = std::numeric_limits<double>::lowest();
        double minimum_y = std::numeric_limits<double>::max();
        double maximum_y = std::numeric_limits<double>::lowest();

        for (const auto& point : owner_.state_.points) {
            if (!point) {
                continue;
            }

            has_point = true;
            minimum_x = std::min(minimum_x, point->relative_position.x);
            maximum_x = std::max(maximum_x, point->relative_position.x);
            minimum_y = std::min(minimum_y, point->relative_position.y);
            maximum_y = std::max(maximum_y, point->relative_position.y);
        }

        if (!has_point) {
            camera_center_ = {};
            pixels_per_world_unit_ = 90.0;
            return;
        }

        const double range_x = std::max(maximum_x - minimum_x, 1.0);
        const double range_y = std::max(maximum_y - minimum_y, 1.0);
        const double available_width = std::max(static_cast<double>(width()) - 120.0, 80.0);
        const double available_height = std::max(static_cast<double>(height()) - 120.0, 80.0);

        pixels_per_world_unit_ = std::clamp(
            std::min(available_width / range_x, available_height / range_y),
            20.0,
            10000.0
        );
        camera_center_ = {
            (minimum_x + maximum_x) / 2.0,
            (minimum_y + maximum_y) / 2.0
        };
    }

    void draw_half_planes(QPainter& painter, QPointF begin, QPointF end) const {
        if (QLineF(begin, end).length() < 0.001) {
            return;
        }

        const QRectF area = QRectF(rect()).adjusted(-1.0, -1.0, 1.0, 1.0);
        const QPolygonF left = clip_rectangle_by_half_plane(area, begin, end, true);
        const QPolygonF right = clip_rectangle_by_half_plane(area, begin, end, false);

        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor{70, 185, 105, 28});
        painter.drawPolygon(left);
        painter.setBrush(QColor{220, 80, 80, 25});
        painter.drawPolygon(right);
    }

    void draw_grid(QPainter& painter) const {
        const double step = nice_grid_step(pixels_per_world_unit_);
        const double left = camera_center_.x() - static_cast<double>(width()) / (2.0 * pixels_per_world_unit_);
        const double right = camera_center_.x() + static_cast<double>(width()) / (2.0 * pixels_per_world_unit_);
        const double bottom = camera_center_.y() - static_cast<double>(height()) / (2.0 * pixels_per_world_unit_);
        const double top = camera_center_.y() + static_cast<double>(height()) / (2.0 * pixels_per_world_unit_);

        painter.save();
        painter.setClipRect(rect());
        painter.setPen(QPen(QColor{115, 125, 140, 45}, 1.0));

        const auto first_x = static_cast<long long>(std::floor(left / step));
        const auto last_x = static_cast<long long>(std::ceil(right / step));
        const auto first_y = static_cast<long long>(std::floor(bottom / step));
        const auto last_y = static_cast<long long>(std::ceil(top / step));

        if (last_x - first_x < 500) {
            for (long long index = first_x; index <= last_x; ++index) {
                const double x = static_cast<double>(index) * step;
                const QPointF screen = world_to_screen({.x = x, .y = 0.0});
                painter.drawLine(QPointF{screen.x(), 0.0}, QPointF{screen.x(), static_cast<double>(height())});
            }
        }

        if (last_y - first_y < 500) {
            for (long long index = first_y; index <= last_y; ++index) {
                const double y = static_cast<double>(index) * step;
                const QPointF screen = world_to_screen({.x = 0.0, .y = y});
                painter.drawLine(QPointF{0.0, screen.y()}, QPointF{static_cast<double>(width()), screen.y()});
            }
        }

        painter.setPen(QPen(QColor{75, 85, 100, 100}, 1.3));
        const QPointF x_axis = world_to_screen({.x = 0.0, .y = 0.0});
        if (x_axis.y() >= 0.0 && x_axis.y() <= height()) {
            painter.drawLine(QPointF{0.0, x_axis.y()}, QPointF{static_cast<double>(width()), x_axis.y()});
        }
        if (x_axis.x() >= 0.0 && x_axis.x() <= width()) {
            painter.drawLine(QPointF{x_axis.x(), 0.0}, QPointF{x_axis.x(), static_cast<double>(height())});
        }
        painter.restore();
    }

    void draw_segment(QPainter& painter, QPointF begin, QPointF end) const {
        const QPointF delta = end - begin;
        const double length = std::hypot(delta.x(), delta.y());
        if (length < 0.001) {
            return;
        }

        const QPointF direction = delta / length;
        const double extension = std::hypot(static_cast<double>(width()), static_cast<double>(height())) * 2.0;

        painter.save();
        painter.setPen(QPen(QColor{65, 70, 78, 170}, 1.3, Qt::DashLine));
        painter.drawLine(begin - direction * extension, end + direction * extension);

        painter.setPen(QPen(QColor{20, 23, 28}, 3.2, Qt::SolidLine, Qt::RoundCap));
        painter.drawLine(begin, end);

        const QPointF normal{-direction.y(), direction.x()};
        const QPointF arrow_base = end - direction * 14.0;
        const QPolygonF arrow{
            end,
            arrow_base + normal * 6.5,
            arrow_base - normal * 6.5
        };
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor{20, 23, 28});
        painter.drawPolygon(arrow);
        painter.restore();
    }

    void draw_point(QPainter& painter, std::size_t index, QPointF position) const {
        const bool hovered = hovered_point_ && *hovered_point_ == index;
        const bool is_target = index == 2;
        QColor fill = is_target ? point_color(owner_.state_.effective_side) : QColor{22, 25, 30};

        if (hovered) {
            fill = is_target ? fill.lighter(145) : QColor{65, 135, 220};
            painter.setPen(QPen(QColor{75, 145, 235, 100}, 7.0));
            painter.setBrush(Qt::NoBrush);
            painter.drawEllipse(position, 9.5, 9.5);
        }

        painter.setPen(QPen(QColor{255, 255, 255, 230}, 1.2));
        painter.setBrush(fill);
        painter.drawEllipse(position, 6.2, 6.2);

        painter.save();
        QFont label_font = painter.font();
        label_font.setBold(true);
        label_font.setPointSize(10);
        painter.setFont(label_font);
        painter.setPen(QColor{25, 28, 33});
        painter.drawText(position + QPointF{9.0, -8.0}, index == 0 ? "A" : index == 1 ? "B" : "P");

        if (is_target) {
            QFont side_font = painter.font();
            side_font.setBold(false);
            side_font.setPointSize(8);
            painter.setFont(side_font);
            painter.setPen(point_color(owner_.state_.effective_side).darker(160));
            painter.drawText(position + QPointF{9.0, 5.0}, side_letter(owner_.state_.effective_side));
        }
        painter.restore();
    }

    void draw_legend(QPainter& painter) const {
        constexpr double panel_width = 190.0;
        constexpr double panel_height = 76.0;
        const QRectF panel{10.0, static_cast<double>(height()) - panel_height - 10.0, panel_width, panel_height};

        painter.save();
        painter.setPen(QPen(QColor{105, 115, 128, 110}, 1.0));
        painter.setBrush(QColor{255, 255, 255, 218});
        painter.drawRoundedRect(panel, 6.0, 6.0);

        const std::array rows{
            std::pair{QColor{34, 170, 84}, QStringLiteral("Left: +1")},
            std::pair{QColor{220, 55, 55}, QStringLiteral("Right: -1")},
            std::pair{QColor{235, 190, 35}, QStringLiteral("On the line: 0")}
        };

        for (std::size_t i = 0; i < rows.size(); ++i) {
            const double y = panel.top() + 19.0 + static_cast<double>(i) * 19.0;
            painter.setPen(QPen(rows[i].first.darker(125), 1.0));
            painter.setBrush(rows[i].first);
            painter.drawEllipse(QPointF{panel.left() + 15.0, y - 4.0}, 5.0, 5.0);
            painter.setPen(QColor{45, 50, 58});
            painter.drawText(QPointF{panel.left() + 28.0, y}, rows[i].second);
        }
        painter.restore();
    }

    void draw_hover_tooltip(QPainter& painter, std::size_t index) const {
        if (index >= owner_.state_.points.size() || !owner_.state_.points[index]) {
            return;
        }

        const QString text = as_qstring(owner_.state_.points[index]->world_coordinates);
        const QFontMetrics metrics(painter.font());
        const int maximum_width = std::max(width() - 24, 80);
        const QRect text_bounds = metrics.boundingRect(
            QRect{0, 0, maximum_width - 18, std::max(height() - 24, 50)},
            Qt::TextWordWrap,
            text
        );

        const QSize bubble_size{
            std::min(text_bounds.width() + 18, maximum_width),
            std::min(text_bounds.height() + 14, std::max(height() - 24, 50))
        };

        double x = hover_position_.x() + 14.0;
        double y = hover_position_.y() + 14.0;
        if (x + bubble_size.width() > width() - 8.0) {
            x = hover_position_.x() - bubble_size.width() - 14.0;
        }
        if (y + bubble_size.height() > height() - 8.0) {
            y = hover_position_.y() - bubble_size.height() - 14.0;
        }
        x = std::clamp(x, 8.0, std::max(8.0, static_cast<double>(width() - bubble_size.width() - 8)));
        y = std::clamp(y, 8.0, std::max(8.0, static_cast<double>(height() - bubble_size.height() - 8)));

        const QRectF bubble{x, y, static_cast<double>(bubble_size.width()), static_cast<double>(bubble_size.height())};
        painter.save();
        painter.setPen(QPen(QColor{70, 78, 90, 210}, 1.0));
        painter.setBrush(QColor{255, 255, 255, 245});
        painter.drawRoundedRect(bubble, 5.0, 5.0);
        painter.setPen(QColor{25, 30, 38});
        painter.drawText(bubble.adjusted(9.0, 7.0, -9.0, -7.0), Qt::TextWordWrap, text);
        painter.restore();
    }
};

OrientationPredicateCanvas::OrientationPredicateCanvas(QWidget* parent)
    : QWidget(parent) {
    auto* root_layout = new QVBoxLayout(this);
    root_layout->setContentsMargins(0, 0, 0, 0);
    root_layout->setSpacing(0);

    auto* toolbar = new QWidget(this);
    auto* toolbar_layout = new QHBoxLayout(toolbar);
    toolbar_layout->setContentsMargins(8, 6, 8, 6);
    toolbar_layout->setSpacing(8);

    online_recalculation_check_ = new QCheckBox(QStringLiteral("Online recalculation"), toolbar);
    infinite_precision_check_ = new QCheckBox(QStringLiteral("Arbitrary-precision arithmetic"), toolbar);
    toolbar_layout->addWidget(online_recalculation_check_);
    toolbar_layout->addWidget(infinite_precision_check_);

    const std::array labels{"A.y", "B.y", "P.y"};
    for (std::size_t i = 0; i < y_inputs_.size(); ++i) {
        y_input_labels_[i] = new QLabel(QString::fromLatin1(labels[i]), toolbar);
        y_inputs_[i] = new QLineEdit(toolbar);
        y_inputs_[i]->setMinimumWidth(105);
        y_inputs_[i]->setPlaceholderText(QStringLiteral("integer_part.(period|repeats)tail"));
        toolbar_layout->addWidget(y_input_labels_[i]);
        toolbar_layout->addWidget(y_inputs_[i], 1);
    }
    toolbar_layout->addStretch(1);
    root_layout->addWidget(toolbar);

    surface_ = new CanvasSurface(*this, this);
    root_layout->addWidget(surface_, 1);

    auto* status_bar = new QWidget(this);
    auto* status_layout = new QHBoxLayout(status_bar);
    status_layout->setContentsMargins(8, 5, 8, 5);
    status_layout->setSpacing(9);

    last_event_label_ = new QLabel(status_bar);
    double_separator_ = new QFrame(status_bar);
    double_separator_->setFrameShape(QFrame::VLine);
    double_separator_->setFrameShadow(QFrame::Sunken);
    double_state_label_ = new QLabel(status_bar);
    infinite_separator_ = new QFrame(status_bar);
    infinite_separator_->setFrameShape(QFrame::VLine);
    infinite_separator_->setFrameShadow(QFrame::Sunken);
    infinite_state_label_ = new QLabel(status_bar);

    status_layout->addWidget(last_event_label_, 1);
    status_layout->addWidget(double_separator_);
    status_layout->addWidget(double_state_label_);
    status_layout->addWidget(infinite_separator_);
    status_layout->addWidget(infinite_state_label_);
    root_layout->addWidget(status_bar);

    connect(online_recalculation_check_, &QCheckBox::toggled, this, [this](bool enabled) {
        if (handlers_.online_recalculation_changed) {
            handlers_.online_recalculation_changed(enabled);
        }
    });

    connect(infinite_precision_check_, &QCheckBox::toggled, this, [this](bool enabled) {
        if (handlers_.infinite_precision_changed) {
            handlers_.infinite_precision_changed(enabled);
        }
    });

    for (std::size_t i = 0; i < y_inputs_.size(); ++i) {
        connect(y_inputs_[i], &QLineEdit::textEdited, this, [this, i](const QString& value) {
            if (handlers_.y_input_changed) {
                handlers_.y_input_changed(i, value.toStdString());
            }
        });
    }

    draw(state_);
}

void OrientationPredicateCanvas::set_handler_add_point(PointAddedHandler handler) {
    handlers_.add_point = std::move(handler);
}

void OrientationPredicateCanvas::set_handler_remove_point(PointRemovedHandler handler) {
    handlers_.remove_point = std::move(handler);
}

void OrientationPredicateCanvas::set_handler_move_point(PointMovedHandler handler) {
    handlers_.move_point = std::move(handler);
}

void OrientationPredicateCanvas::set_handler_online_recalculation_changed(BooleanChangedHandler handler) {
    handlers_.online_recalculation_changed = std::move(handler);
}

void OrientationPredicateCanvas::set_handler_infinite_precision_changed(BooleanChangedHandler handler) {
    handlers_.infinite_precision_changed = std::move(handler);
}

void OrientationPredicateCanvas::set_handler_y_input_changed(YInputChangedHandler handler) {
    handlers_.y_input_changed = std::move(handler);
}

void OrientationPredicateCanvas::draw(const OrientationPredicateViewState& state) {
    const std::size_t previous_point_count = static_cast<std::size_t>(std::ranges::count_if(
        state_.points,
        [](const auto& point) { return point.has_value(); }
    ));
    const std::size_t next_point_count = static_cast<std::size_t>(std::ranges::count_if(
        state.points,
        [](const auto& point) { return point.has_value(); }
    ));
    const bool precision_was_enabled = state_.infinite_precision_enabled;
    const bool frame_changed = state_.frame_revision != state.frame_revision;
    state_ = state;

    {
        const QSignalBlocker blocker{online_recalculation_check_};
        online_recalculation_check_->setChecked(state_.online_recalculation);
    }
    {
        const QSignalBlocker blocker{infinite_precision_check_};
        infinite_precision_check_->setChecked(state_.infinite_precision_enabled);
    }

    for (std::size_t i = 0; i < y_inputs_.size(); ++i) {
        if (y_inputs_[i]->text().toStdString() != state_.y_inputs[i]) {
            const QSignalBlocker blocker{y_inputs_[i]};
            y_inputs_[i]->setText(as_qstring(state_.y_inputs[i]));
        }

        const bool enabled = state_.infinite_precision_enabled;
        y_input_labels_[i]->setEnabled(enabled);
        y_inputs_[i]->setEnabled(enabled);

        if (state_.y_input_errors[i].empty()) {
            y_inputs_[i]->setStyleSheet({});
            y_inputs_[i]->setToolTip({});
        } else {
            y_inputs_[i]->setStyleSheet(
                QStringLiteral("QLineEdit { border: 1px solid #d32f2f; background: #fff0f0; }")
            );
            y_inputs_[i]->setToolTip(as_qstring(state_.y_input_errors[i]));
        }
    }

    last_event_label_->setText(as_qstring(state_.last_event));
    double_state_label_->setText(QStringLiteral("Double: ") + as_qstring(state_.double_world_state));
    infinite_state_label_->setText(QStringLiteral("Arbitrary-precision arithmetic: ") + as_qstring(state_.infinite_world_state));
    infinite_separator_->setVisible(state_.infinite_precision_enabled);
    infinite_state_label_->setVisible(state_.infinite_precision_enabled);
    double_separator_->setVisible(true);

    surface_->state_changed(
        next_point_count > previous_point_count
        || (!precision_was_enabled && state_.infinite_precision_enabled)
        || frame_changed
    );
}
}
