#include <geometry/ui/utils/coordinate_plane_canvas.hpp>

using geometry::ui::utils::coordinate_plane_canvas::PointSettings;
using geometry::ui::utils::coordinate_plane_canvas::CoordinatePlaneCanvas;

CoordinatePlaneCanvas::CoordinatePlaneCanvas(QWidget* parent, const CanvasSettings& settings): QWidget{parent}, settings_{settings} {
    setMinimumSize(400, 300);
    setMouseTracking(true);
}

void CoordinatePlaneCanvas::request_point_add(const Point2D<>& point) const {
    if (point_add_requested_handler_) {
        point_add_requested_handler_(point);
    }
}

void CoordinatePlaneCanvas::request_point_move(const size_t index, const Point2D<>& new_position) const {
    if (point_move_requested_handler_) {
        point_move_requested_handler_(index, new_position + active_point_->dragging_offset);
    }
}

void CoordinatePlaneCanvas::request_point_delete(const size_t index) const {
    if (point_delete_requested_handler_) {
        point_delete_requested_handler_(index);
    }
}

[[nodiscard]] Point2D<> CoordinatePlaneCanvas::screen_to_world(const QPointF& position) const {
    const auto point = position - scroll_offset_;
    return Point2D{point.x(), point.y()};
}

[[nodiscard]] QPointF CoordinatePlaneCanvas::world_to_screen(const Point2D<>& point) const {
    return QPointF{point.x, point.y} + scroll_offset_;
}

[[nodiscard]] std::optional<size_t> CoordinatePlaneCanvas::find_nearest_point(const Point2D<>& point, const double radius) const {
    const auto squared_radius = radius * radius;
    for (size_t index = points_.size(); index-- != 0;) {
        if ((points_[index] - point).squared_norm() <= squared_radius) {
            return index;
        }
    }
    return std::nullopt;
}

[[nodiscard]] std::optional<size_t> CoordinatePlaneCanvas::find_nearest_point(const Point2D<>& point) const {
    return find_nearest_point(point, settings_.point.radius);
}

[[nodiscard]] bool CoordinatePlaneCanvas::is_dragging() const {
    return active_point_.has_value() && active_point_->type == ActivePoint::Types::Dragging;
}

[[nodiscard]] bool CoordinatePlaneCanvas::is_hovering() const {
    return active_point_.has_value() && active_point_->type == ActivePoint::Types::Hovered;
}

PointSettings CoordinatePlaneCanvas::get_active_point_settings() const {
    return is_dragging() ? settings_.dragged_point : settings_.hovered_point;;
}

void CoordinatePlaneCanvas::set_up_drawing(QPainter& painter) const {
    painter.setRenderHint(QPainter::Antialiasing);
}

void CoordinatePlaneCanvas::draw_screen_point(QPainter& painter, const QPointF& point, const double radius) const {
    painter.drawEllipse(point, radius, radius);
}

void CoordinatePlaneCanvas::draw_world_point(QPainter& painter, const Point2D<>& point, const double radius) const {
    draw_screen_point(painter, world_to_screen(point), radius);
}

void CoordinatePlaneCanvas::draw_background(QPainter& painter) const {
    painter.fillRect(rect(), settings_.background_color);
}

void CoordinatePlaneCanvas::draw_grid(QPainter& painter) const {
    if (settings_.grid.step <= 0.0) {
        return;
    }

    const int subdivisions = settings_.grid.sublines + 1;
    const double minor_step = settings_.grid.step / subdivisions;

    const double left = -scroll_offset_.x();
    const double top = -scroll_offset_.y();
    const double right = left + width();
    const double bottom = top + height();

    const auto first_x = static_cast<long long>(std::floor(left / minor_step));
    const auto last_x = static_cast<long long>(std::ceil(right / minor_step));
    const auto first_y = static_cast<long long>(std::floor(top / minor_step));
    const auto last_y = static_cast<long long>(std::ceil(bottom / minor_step));

    painter.save();
    painter.translate(scroll_offset_);
    painter.setRenderHint(QPainter::Antialiasing, false);

    const QPen minor_pen{settings_.grid.minor_color, 1.0};
    const QPen major_pen{settings_.grid.major_color, 1.0};
    const QPen axis_pen{settings_.grid.axis_color, settings_.grid.axis_width};

    for (long long i = first_x; i <= last_x; ++i) {
        const double x = static_cast<double>(i) * minor_step;
        if (i == 0) {
            painter.setPen(axis_pen);
        } else if (i % subdivisions == 0) {
            painter.setPen(major_pen);
        } else {
            painter.setPen(minor_pen);
        }
        painter.drawLine(QPointF{x, top}, QPointF{x, bottom});
    }

    for (long long i = first_y; i <= last_y; ++i) {
        const double y = static_cast<double>(i) * minor_step;
        if (i == 0) {
            painter.setPen(axis_pen);
        } else if (i % subdivisions == 0) {
            painter.setPen(major_pen);
        } else {
            painter.setPen(minor_pen);
        }
        painter.drawLine(QPointF{left, y}, QPointF{right, y});
    }

    painter.restore();
}

void CoordinatePlaneCanvas::draw_points(QPainter& painter) const {
    painter.save();
    painter.translate(scroll_offset_);
    painter.setPen(palette().text().color());
    painter.setBrush(palette().text());
    for (const auto& point : points_) {
        draw_screen_point(painter, QPointF{point.x, point.y}, settings_.point.radius);
    }
    painter.restore();
}

void CoordinatePlaneCanvas::draw_active_point(QPainter& painter) const {
    if (!active_point_.has_value()) {
        return;
    }

    const auto point = points_[active_point_.value().index];
    const auto [color, radius] = get_active_point_settings();

    painter.setPen(color.pen_color);
    painter.setBrush(color.brush_color);
    draw_world_point(painter, point, radius);
}

void CoordinatePlaneCanvas::draw_tooltip(QPainter& painter, const Point2D<>& point, const double point_radius) const {
    const auto text = QString::fromStdString(std::format(
        std::runtime_format("({:.{}f}, {:.{}f})"), // TODO clangd complains without std::runtime_format, but the code is correct. Remove std::runtime_format after updating clangd if it stops complaining.
        point.x,
        settings_.tooltip.display_precision,
        point.y,
        settings_.tooltip.display_precision
    ));

    const QFontMetrics metrics{painter.font()};
    const auto text_rect = metrics.boundingRect(text);
    const int text_offset = static_cast<int>(ceil(point_radius)) + settings_.tooltip.margin;

    auto position = world_to_screen(point);
    position.rx() += text_offset;
    position.ry() -= text_offset;

    if (position.x() + text_rect.width() > width() - settings_.tooltip.margin) {
        position.rx() -= 2 * text_offset + text_rect.width();
    }
    if (position.y() - text_rect.height() < settings_.tooltip.margin) {
        position.ry() += 2 * text_offset + text_rect.height();
    }

    const QRectF background_rect{
        position.x() - settings_.tooltip.padding,
        position.y() - metrics.ascent() - settings_.tooltip.padding,
        static_cast<double>(text_rect.width() + settings_.tooltip.padding * 2),
        static_cast<double>(metrics.height() + settings_.tooltip.padding * 2)
    };

    auto bg_color = palette().toolTipBase().color();
    bg_color.setAlpha(settings_.tooltip.background_rect_alpha);

    painter.setPen(palette().mid().color());
    painter.setBrush(bg_color);
    painter.drawRoundedRect(background_rect, settings_.tooltip.background_rect_corner_radius, settings_.tooltip.background_rect_corner_radius);

    painter.setPen(palette().toolTipText().color());
    painter.drawText(position, text);
}

void CoordinatePlaneCanvas::draw_active_point_tooltip(QPainter& painter) const {
    if (!active_point_.has_value()) {
        return;
    }
    draw_tooltip(painter, points_[active_point_.value().index], get_active_point_settings().radius);
}

void CoordinatePlaneCanvas::handle_left_click(const Point2D<>& position) {
    if (is_dragging()) {
        return;
    }

    if (const auto nearest_point_index = find_nearest_point(position)) {
        active_point_ = ActivePoint{
            .index = nearest_point_index.value(),
            .type = ActivePoint::Types::Dragging,
            .dragging_offset = points_[nearest_point_index.value()] - position
        };
        return request_point_move(active_point_->index, position);
    }

    request_point_add(position);
    handle_hover(position);
}

void CoordinatePlaneCanvas::handle_right_click(const Point2D<>& position) {
    if (is_dragging()) {
        request_point_delete(active_point_->index);
        active_point_.reset();
    } else if (const auto hit_point_index = find_nearest_point(position)) {
        request_point_delete(hit_point_index.value());
    }
    handle_hover(position);
}

void CoordinatePlaneCanvas::handle_hover(const Point2D<>& position) {
    const auto nearest_point = find_nearest_point(position);
    if (!is_hovering() && !nearest_point.has_value() || is_hovering() && active_point_->index == nearest_point) {
        return;
    }

    if (nearest_point.has_value()) {
        active_point_ = ActivePoint{
            .index = nearest_point.value(),
            .type = ActivePoint::Types::Hovered
        };
    } else {
        active_point_.reset();
    }
    update();
}

void CoordinatePlaneCanvas::handle_mouse_press_event(QMouseEvent* event) {
    const auto position = screen_to_world(event->position());
    switch (event->button()) {
        case Qt::LeftButton:
            handle_left_click(position);
            break;
        case Qt::RightButton:
            handle_right_click(position);
            break;
        default:
            QWidget::mousePressEvent(event);
            return;
    }
    event->accept();
}

void CoordinatePlaneCanvas::handle_mouse_release_event(QMouseEvent* event) {
    if (event->button() != Qt::LeftButton || !is_dragging()) {
        return QWidget::mouseReleaseEvent(event);
    }

    active_point_.reset();
    handle_hover(screen_to_world(event->position()));
    event->accept();
}

void CoordinatePlaneCanvas::handle_mouse_move_event(QMouseEvent* event) {
    const auto position = screen_to_world(event->position());
    if (is_dragging()) {
        event->accept();
        return request_point_move(active_point_->index, position);
    }

    handle_hover(position);
    return QWidget::mouseMoveEvent(event);
}

void CoordinatePlaneCanvas::handle_leave_event(QEvent* event) {
    if (is_hovering()) {
        active_point_.reset();
        update();
    }
    QWidget::leaveEvent(event);
}

void CoordinatePlaneCanvas::handle_wheel_event(QWheelEvent* event) {
    const QPoint delta = event->angleDelta();
    if (delta.isNull()) {
        QWidget::wheelEvent(event);
        return;
    }

    const bool shift_pressed = event->modifiers() & Qt::ShiftModifier;
    const int delta_x = shift_pressed && delta.x() == 0 ? delta.y() : delta.x();
    const int delta_y = shift_pressed ? 0 : delta.y();

    scroll_offset_.rx() += delta_x * settings_.scroll_speed;
    scroll_offset_.ry() += delta_y * settings_.scroll_speed;

    const Point2D<> world_pos = screen_to_world(event->position());
    if (is_dragging()) {
        request_point_move(active_point_->index, world_pos);
    } else {
        handle_hover(world_pos);
    }

    update();
    event->accept();
}

void CoordinatePlaneCanvas::paint(QPaintEvent*) {
    QPainter painter{this};
    set_up_drawing(painter);
    draw_background(painter);
    draw_grid(painter);
    draw_points(painter);
    draw_active_point(painter);
    draw_active_point_tooltip(painter);
}

void CoordinatePlaneCanvas::mousePressEvent(QMouseEvent* event) {
    handle_mouse_press_event(event);
}

void CoordinatePlaneCanvas::mouseReleaseEvent(QMouseEvent* event) {
    handle_mouse_release_event(event);
}

void CoordinatePlaneCanvas::mouseMoveEvent(QMouseEvent* event) {
    handle_mouse_move_event(event);
}

void CoordinatePlaneCanvas::leaveEvent(QEvent* event) {
    handle_leave_event(event);
}

void CoordinatePlaneCanvas::wheelEvent(QWheelEvent* event) {
    handle_wheel_event(event);
}

void CoordinatePlaneCanvas::paintEvent(QPaintEvent* event) {
    paint(event);
}

void CoordinatePlaneCanvas::set_points(std::span<const Point2D<>> points) {
    if (points_.size() != points.size()) {
        active_point_.reset();
    }

    points_.assign(points.begin(), points.end());
    update();
}

void CoordinatePlaneCanvas::set_point_add_requested_handler(PointAddRequestedHandler handler) {
    point_add_requested_handler_ = std::move(handler);
}

void CoordinatePlaneCanvas::set_point_move_requested_handler(PointMoveRequestedHandler handler) {
    point_move_requested_handler_ = std::move(handler);
}

void CoordinatePlaneCanvas::set_point_delete_requested_handler(PointDeleteRequestedHandler handler) {
    point_delete_requested_handler_ = std::move(handler);
}
