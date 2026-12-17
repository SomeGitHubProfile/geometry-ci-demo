#include <geometry/ui/orientation_predicate_widget/orientation_predicate_canvas.hpp>

#include <geometry/maths/types/decimal.hpp>

#include <QCheckBox>
#include <QColor>
#include <QFont>
#include <QFontMetrics>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineF>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPaintEvent>
#include <QPainter>
#include <QPointF>
#include <QRectF>
#include <QPen>
#include <QPolygonF>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSize>
#include <QVBoxLayout>
#include <QWheelEvent>

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>
#include <ranges>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

namespace geometry::ui::orientation_predicate {
namespace {

using ExactNumber = Decimal<>;
using presentation::orientation_predicate::OrientationPredicateViewState;
using presentation::orientation_predicate::OrientationSide;
using presentation::orientation_predicate::WorldPoint;

struct ExactWorldPoint {
    ExactNumber x;
    ExactNumber y;
};

constexpr double point_hit_radius = 12.0;
constexpr double double_pixels_per_world_unit = 10.0;
constexpr double infinite_pixels_per_world_unit = 1.0e164;
constexpr double minimum_pixels_per_world_unit = 1.0e-200;
constexpr double maximum_pixels_per_world_unit = 1.0e200;

[[nodiscard]] QString as_qstring(const std::string& text) {
    return QString::fromStdString(text);
}

[[nodiscard]] std::string double_to_plain_decimal(double value) {
    if (!std::isfinite(value) || value == 0.0) {
        return "0";
    }

    std::array<char, 128> buffer{};
    const auto [end, error] = std::to_chars(
        buffer.data(),
        buffer.data() + buffer.size(),
        value,
        std::chars_format::general
    );
    if (error != std::errc{}) {
        return "0";
    }

    std::string token(buffer.data(), end);
    const std::size_t exponent_position = token.find_first_of("eE");
    int exponent{};
    if (exponent_position != std::string::npos) {
        std::string_view exponent_text{token.data() + exponent_position + 1, token.size() - exponent_position - 1};
        if (exponent_text.starts_with('+')) {
            exponent_text.remove_prefix(1);
        }
        const auto [exponent_end, exponent_error] = std::from_chars(
            exponent_text.data(),
            exponent_text.data() + exponent_text.size(),
            exponent
        );
        if (exponent_error != std::errc{} || exponent_end != exponent_text.data() + exponent_text.size()) {
            return "0";
        }
        token.resize(exponent_position);
    }

    const bool negative = token.starts_with('-');
    if (negative || token.starts_with('+')) {
        token.erase(token.begin());
    }

    const std::size_t decimal_position = token.find('.');
    const std::size_t digits_before_decimal = decimal_position == std::string::npos
        ? token.size()
        : decimal_position;

    std::string digits;
    digits.reserve(token.size());
    for (char character : token) {
        if (character != '.') {
            digits.push_back(character);
        }
    }

    const long long new_decimal_position = static_cast<long long>(digits_before_decimal) + exponent;
    std::string result;
    if (negative) {
        result.push_back('-');
    }

    if (new_decimal_position <= 0) {
        result.append("0.");
        result.append(static_cast<std::size_t>(-new_decimal_position), '0');
        result.append(digits);
    } else if (static_cast<std::size_t>(new_decimal_position) >= digits.size()) {
        result.append(digits);
        result.append(static_cast<std::size_t>(new_decimal_position) - digits.size(), '0');
    } else {
        result.append(digits.substr(0, static_cast<std::size_t>(new_decimal_position)));
        result.push_back('.');
        result.append(digits.substr(static_cast<std::size_t>(new_decimal_position)));
    }
    return result;
}

[[nodiscard]] ExactNumber exact_from_double(double value) {
    return ExactNumber{double_to_plain_decimal(value)};
}

[[nodiscard]] double to_double(const ExactNumber& value) noexcept {
    const std::string text = value.to_string();
    double result{};
    const auto [end, error] = std::from_chars(
        text.data(),
        text.data() + text.size(),
        result,
        std::chars_format::general
    );
    if (error == std::errc{} && end == text.data() + text.size()) {
        return result;
    }
    if (error == std::errc::result_out_of_range) {
        const bool negative = !text.empty() && text.front() == '-';
        const std::size_t sign_offset = (!text.empty() && (text.front() == '-' || text.front() == '+')) ? 1 : 0;
        const std::size_t first_nonzero = text.find_first_of("123456789", sign_offset);
        if (first_nonzero == std::string::npos) {
            return 0.0;
        }

        const std::size_t decimal_position = text.find('.');
        const std::size_t integer_digits = decimal_position == std::string::npos
            ? text.size() - sign_offset
            : decimal_position - sign_offset;
        const long long exponent10 = first_nonzero - sign_offset < integer_digits
            ? static_cast<long long>(integer_digits - (first_nonzero - sign_offset) - 1)
            : -static_cast<long long>((first_nonzero - sign_offset) - integer_digits);

        if (exponent10 < -323) {
            return 0.0;
        }
        return negative ? -std::numeric_limits<double>::max() : std::numeric_limits<double>::max();
    }
    return 0.0;
}

[[nodiscard]] ExactWorldPoint parse_world_point(const WorldPoint& point) {
    return {
        .x = ExactNumber{point.x},
        .y = ExactNumber{point.y}
    };
}

[[nodiscard]] WorldPoint to_world_point(const ExactWorldPoint& point) {
    return {
        .x = point.x.to_string(),
        .y = point.y.to_string()
    };
}

[[nodiscard]] QColor side_color(OrientationSide side) noexcept {
    switch (side) {
        case OrientationSide::Left:
            return QColor{34, 170, 84};
        case OrientationSide::Right:
            return QColor{220, 55, 55};
        case OrientationSide::OnLine:
            return QColor{225, 175, 25};
    }
    return QColor{225, 175, 25};
}

[[nodiscard]] QString side_letter(OrientationSide side, bool lowercase = false) {
    switch (side) {
        case OrientationSide::Left:
            return lowercase ? QStringLiteral("l") : QStringLiteral("L");
        case OrientationSide::Right:
            return lowercase ? QStringLiteral("r") : QStringLiteral("R");
        case OrientationSide::OnLine:
            return lowercase ? QStringLiteral("n") : QStringLiteral("N");
    }
    return lowercase ? QStringLiteral("n") : QStringLiteral("N");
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

[[nodiscard]] QPolygonF clip_rectangle_by_half_plane(
    const QRectF& rectangle,
    QPointF line_begin,
    QPointF line_end,
    bool world_left
) {
    const auto cross = [line_begin, line_end](QPointF point) {
        const QPointF direction = line_end - line_begin;
        const QPointF offset = point - line_begin;
        return direction.x() * offset.y() - direction.y() * offset.x();
    };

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

    const auto is_inside = [&cross, world_left](QPointF point) {
        const double value = cross(point);
        return world_left ? value <= 0.0 : value >= 0.0;
    };

    QPointF previous = input.back();
    bool previous_inside = is_inside(previous);
    for (const QPointF current : input) {
        const bool current_inside = is_inside(current);
        if (current_inside != previous_inside) {
            const double previous_value = cross(previous);
            const double current_value = cross(current);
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
    ExactNumber camera_center_x_{};
    ExactNumber camera_center_y_{};
    double pixels_per_world_unit_{double_pixels_per_world_unit};
    bool precision_mode_{};

    std::optional<std::size_t> dragged_point_;
    std::optional<std::size_t> hovered_point_;
    std::optional<ExactWorldPoint> drag_start_mouse_world_;
    std::optional<ExactWorldPoint> drag_start_point_world_;
    QPointF hover_position_;

    bool panning_{};
    QPointF pan_start_mouse_position_;
    ExactNumber pan_start_center_x_{};
    ExactNumber pan_start_center_y_{};

public:
    explicit CanvasSurface(OrientationPredicateCanvas& owner, QWidget* parent)
        : QWidget(parent), owner_(owner) {
        setMinimumSize(320, 240);
        setMouseTracking(true);
        setFocusPolicy(Qt::StrongFocus);
        setCursor(Qt::CrossCursor);
    }

    void state_changed(bool precision_mode, bool points_removed) {
        if (precision_mode != precision_mode_) {
            precision_mode_ = precision_mode;
            pixels_per_world_unit_ = precision_mode_
                ? infinite_pixels_per_world_unit
                : double_pixels_per_world_unit;
        }

        if (points_removed) {
            hovered_point_.reset();
            cancel_drag();
        }
        if (hovered_point_ && !owner_.state_.points[*hovered_point_]) {
            hovered_point_.reset();
        }
        if (dragged_point_ && !owner_.state_.points[*dragged_point_]) {
            cancel_drag();
        }
        update();
        return;
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.fillRect(rect(), QColor{249, 250, 252});

        const auto& points = owner_.state_.points;
        if (points[0] && points[1]) {
            const QPointF begin = world_to_screen(points[0]->coordinates);
            const QPointF end = world_to_screen(points[1]->coordinates);
            draw_half_planes(painter, begin, end);
        }

        draw_grid(painter);

        if (points[0] && points[1]) {
            const QPointF begin = world_to_screen(points[0]->coordinates);
            const QPointF end = world_to_screen(points[1]->coordinates);
            draw_segment(painter, begin, end);
        }

        for (std::size_t i = 0; i < points.size(); ++i) {
            if (points[i]) {
                draw_point(painter, i, world_to_screen(points[i]->coordinates));
            }
        }

        draw_legend(painter);
        if (hovered_point_ && points[*hovered_point_]) {
            draw_hover_tooltip(painter, *hovered_point_);
        }
        return;
    }

    void mousePressEvent(QMouseEvent* event) override {
        const QPointF position = event->position();
        const std::optional<std::size_t> hit = hit_test(position);

        if (event->button() == Qt::RightButton) {
            if (hit && owner_.handlers_.remove_point) {
                owner_.handlers_.remove_point(*hit);
            } else {
                panning_ = true;
                pan_start_mouse_position_ = position;
                pan_start_center_x_ = camera_center_x_;
                pan_start_center_y_ = camera_center_y_;
                setCursor(Qt::SizeAllCursor);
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
            drag_start_point_world_ = parse_world_point(owner_.state_.points[*hit]->coordinates);
            hovered_point_ = hit;
            hover_position_ = position;
            setCursor(Qt::ClosedHandCursor);
        } else if (point_count() < 3 && owner_.handlers_.add_point) {
            owner_.handlers_.add_point(to_world_point(screen_to_world(position)));
        }

        event->accept();
        update();
        return;
    }

    void mouseMoveEvent(QMouseEvent* event) override {
        const QPointF position = event->position();
        hover_position_ = position;

        if (panning_) {
            const double horizontal_delta = (position.x() - pan_start_mouse_position_.x())
                / pixels_per_world_unit_;
            const double vertical_delta = (position.y() - pan_start_mouse_position_.y())
                / pixels_per_world_unit_;
            camera_center_x_ = pan_start_center_x_ - exact_from_double(horizontal_delta);
            camera_center_y_ = pan_start_center_y_ + exact_from_double(vertical_delta);
            update();
            event->accept();
            return;
        }

        if (dragged_point_ && drag_start_mouse_world_ && drag_start_point_world_) {
            const ExactWorldPoint current_mouse_world = screen_to_world(position);
            const ExactWorldPoint movement{
                .x = current_mouse_world.x - drag_start_mouse_world_->x,
                .y = current_mouse_world.y - drag_start_mouse_world_->y
            };
            const ExactWorldPoint new_point{
                .x = drag_start_point_world_->x + movement.x,
                .y = drag_start_point_world_->y + movement.y
            };

            if (owner_.handlers_.move_point) {
                owner_.handlers_.move_point(*dragged_point_, to_world_point(new_point));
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
        return;
    }

    void mouseReleaseEvent(QMouseEvent* event) override {
        if (event->button() == Qt::LeftButton && dragged_point_) {
            cancel_drag();
            setCursor(hovered_point_ ? Qt::OpenHandCursor : Qt::CrossCursor);
            update();
            event->accept();
            return;
        }
        if (event->button() == Qt::RightButton && panning_) {
            panning_ = false;
            setCursor(hovered_point_ ? Qt::OpenHandCursor : Qt::CrossCursor);
            update();
            event->accept();
            return;
        }
        QWidget::mouseReleaseEvent(event);
        return;
    }

    void wheelEvent(QWheelEvent* event) override {
        const QPointF cursor = event->position();
        const ExactWorldPoint world_before_zoom = screen_to_world(cursor);
        const double factor = std::pow(1.0015, static_cast<double>(event->angleDelta().y()));

        pixels_per_world_unit_ = std::clamp(
            pixels_per_world_unit_ * factor,
            minimum_pixels_per_world_unit,
            maximum_pixels_per_world_unit
        );

        const ExactWorldPoint world_after_zoom = screen_to_world(cursor);
        camera_center_x_ += world_before_zoom.x - world_after_zoom.x;
        camera_center_y_ += world_before_zoom.y - world_after_zoom.y;
        update();
        event->accept();
        return;
    }

    void leaveEvent(QEvent* event) override {
        if (!dragged_point_ && !panning_) {
            hovered_point_.reset();
            update();
        }
        QWidget::leaveEvent(event);
        return;
    }

private:
    [[nodiscard]] std::size_t point_count() const noexcept {
        return static_cast<std::size_t>(std::ranges::count_if(
            owner_.state_.points,
            [](const auto& point) { return point.has_value(); }
        ));
    }

    void cancel_drag() noexcept {
        dragged_point_.reset();
        drag_start_mouse_world_.reset();
        drag_start_point_world_.reset();
        return;
    }

    [[nodiscard]] ExactWorldPoint screen_to_world(QPointF position) const {
        const double horizontal_delta = (position.x() - static_cast<double>(width()) / 2.0)
            / pixels_per_world_unit_;
        const double vertical_delta = (static_cast<double>(height()) / 2.0 - position.y())
            / pixels_per_world_unit_;
        return {
            .x = camera_center_x_ + exact_from_double(horizontal_delta),
            .y = camera_center_y_ + exact_from_double(vertical_delta)
        };
    }

    [[nodiscard]] QPointF world_to_screen(const WorldPoint& point) const {
        const ExactNumber world_x{point.x};
        const ExactNumber world_y{point.y};
        const double horizontal_delta = to_double(world_x - camera_center_x_);
        const double vertical_delta = to_double(world_y - camera_center_y_);

        const double screen_x = static_cast<double>(width()) / 2.0
            + horizontal_delta * pixels_per_world_unit_;
        const double screen_y = static_cast<double>(height()) / 2.0
            - vertical_delta * pixels_per_world_unit_;
        return {
            std::isfinite(screen_x) ? std::clamp(screen_x, -1.0e9, 1.0e9) : 1.0e9,
            std::isfinite(screen_y) ? std::clamp(screen_y, -1.0e9, 1.0e9) : 1.0e9
        };
    }

    [[nodiscard]] std::optional<std::size_t> hit_test(QPointF screen_position) const {
        std::optional<std::size_t> closest;
        double closest_distance = point_hit_radius;
        for (std::size_t i = 0; i < owner_.state_.points.size(); ++i) {
            if (!owner_.state_.points[i]) {
                continue;
            }

            const QPointF point_position = world_to_screen(owner_.state_.points[i]->coordinates);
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
        return;
    }

    void draw_grid(QPainter& painter) const {
        const double step = nice_grid_step(pixels_per_world_unit_);
        const double center_x = to_double(camera_center_x_);
        const double center_y = to_double(camera_center_y_);
        const double half_width = static_cast<double>(width()) / (2.0 * pixels_per_world_unit_);
        const double half_height = static_cast<double>(height()) / (2.0 * pixels_per_world_unit_);
        const double left = center_x - half_width;
        const double right = center_x + half_width;
        const double bottom = center_y - half_height;
        const double top = center_y + half_height;

        painter.save();
        painter.setClipRect(rect());
        painter.setPen(QPen(QColor{115, 125, 140, 45}, 1.0));

        const double first_x_value = std::floor(left / step);
        const double last_x_value = std::ceil(right / step);
        const double first_y_value = std::floor(bottom / step);
        const double last_y_value = std::ceil(top / step);
        constexpr double max_grid_index = 9.0e15;

        if (std::isfinite(first_x_value) && std::isfinite(last_x_value)
            && std::abs(first_x_value) < max_grid_index && std::abs(last_x_value) < max_grid_index
            && last_x_value - first_x_value < 500.0) {
            for (long long index = static_cast<long long>(first_x_value);
                 index <= static_cast<long long>(last_x_value);
                 ++index) {
                const double world_x = static_cast<double>(index) * step;
                const double screen_x = static_cast<double>(width()) / 2.0
                    + (world_x - center_x) * pixels_per_world_unit_;
                painter.drawLine(QPointF{screen_x, 0.0}, QPointF{screen_x, static_cast<double>(height())});
            }
        }

        if (std::isfinite(first_y_value) && std::isfinite(last_y_value)
            && std::abs(first_y_value) < max_grid_index && std::abs(last_y_value) < max_grid_index
            && last_y_value - first_y_value < 500.0) {
            for (long long index = static_cast<long long>(first_y_value);
                 index <= static_cast<long long>(last_y_value);
                 ++index) {
                const double world_y = static_cast<double>(index) * step;
                const double screen_y = static_cast<double>(height()) / 2.0
                    - (world_y - center_y) * pixels_per_world_unit_;
                painter.drawLine(QPointF{0.0, screen_y}, QPointF{static_cast<double>(width()), screen_y});
            }
        }

        painter.setPen(QPen(QColor{75, 85, 100, 120}, 1.35));
        const double x_axis_y = static_cast<double>(height()) / 2.0
            + center_y * pixels_per_world_unit_;
        const double y_axis_x = static_cast<double>(width()) / 2.0
            - center_x * pixels_per_world_unit_;
        if (std::isfinite(x_axis_y) && x_axis_y >= 0.0 && x_axis_y <= height()) {
            painter.drawLine(QPointF{0.0, x_axis_y}, QPointF{static_cast<double>(width()), x_axis_y});
        }
        if (std::isfinite(y_axis_x) && y_axis_x >= 0.0 && y_axis_x <= width()) {
            painter.drawLine(QPointF{y_axis_x, 0.0}, QPointF{y_axis_x, static_cast<double>(height())});
        }

        painter.restore();
        return;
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

        // The arrowhead points to B, but is deliberately placed before the B marker.
        const QPointF normal{-direction.y(), direction.x()};
        const double tip_offset = std::min(24.0, length * 0.28);
        const QPointF arrow_tip = end - direction * tip_offset;
        const QPointF arrow_base = arrow_tip - direction * 12.0;
        const QPolygonF arrow{
            arrow_tip,
            arrow_base + normal * 6.5,
            arrow_base - normal * 6.5
        };
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor{20, 23, 28});
        painter.drawPolygon(arrow);
        painter.restore();
        return;
    }

    void draw_point(QPainter& painter, std::size_t index, QPointF position) const {
        const bool hovered = hovered_point_ && *hovered_point_ == index;
        const bool is_target = index == 2;
        const OrientationSide point_side = owner_.state_.infinite_precision_enabled
            && owner_.state_.has_infinite_result
            ? owner_.state_.infinite_side
            : owner_.state_.double_side;

        QColor fill = is_target ? side_color(point_side) : QColor{22, 25, 30};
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
        const QString name = index == 0 ? QStringLiteral("A")
            : index == 1 ? QStringLiteral("B")
            : QStringLiteral("P");

        QFont name_font = painter.font();
        name_font.setBold(true);
        name_font.setPointSize(11);
        painter.setFont(name_font);
        painter.setPen(QColor{25, 28, 33});
        const QFontMetrics name_metrics{name_font};
        painter.drawText(
            position + QPointF{-static_cast<double>(name_metrics.horizontalAdvance(name)) - 10.0,
                               static_cast<double>(name_metrics.ascent()) / 2.0},
            name
        );

        if (is_target) {
            QFont result_font = painter.font();
            result_font.setBold(true);
            result_font.setPointSize(8);
            painter.setFont(result_font);

            if (owner_.state_.has_double_result) {
                painter.setPen(side_color(owner_.state_.double_side));
                painter.drawText(position + QPointF{10.0, -5.0}, side_letter(owner_.state_.double_side));
            }
            if (owner_.state_.infinite_precision_enabled && owner_.state_.has_infinite_result) {
                painter.setPen(side_color(owner_.state_.infinite_side));
                painter.drawText(
                    position + QPointF{10.0, 10.0},
                    side_letter(owner_.state_.infinite_side, true)
                );
            }
        }
        painter.restore();
        return;
    }

    void draw_legend(QPainter& painter) const {
        constexpr double panel_width = 190.0;
        constexpr double panel_height = 76.0;
        const QRectF panel{
            10.0,
            static_cast<double>(height()) - panel_height - 10.0,
            panel_width,
            panel_height
        };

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
        return;
    }

    void draw_hover_tooltip(QPainter& painter, std::size_t index) const {
        if (index >= owner_.state_.points.size() || !owner_.state_.points[index]) {
            return;
        }

        const QString text = as_qstring(owner_.state_.points[index]->world_coordinates);
        const QFontMetrics metrics{painter.font()};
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

        const QRectF bubble{
            x,
            y,
            static_cast<double>(bubble_size.width()),
            static_cast<double>(bubble_size.height())
        };
        painter.save();
        painter.setPen(QPen(QColor{70, 78, 90, 210}, 1.0));
        painter.setBrush(QColor{255, 255, 255, 245});
        painter.drawRoundedRect(bubble, 5.0, 5.0);
        painter.setPen(QColor{25, 30, 38});
        painter.drawText(bubble.adjusted(9.0, 7.0, -9.0, -7.0), Qt::TextWordWrap, text);
        painter.restore();
        return;
    }
};

OrientationPredicateCanvas::OrientationPredicateCanvas(QWidget* parent)
    : QWidget(parent) {
    auto* root_layout = new QVBoxLayout(this);
    root_layout->setContentsMargins(0, 0, 0, 0);
    root_layout->setSpacing(0);

    auto* toolbar = new QWidget(this);
    auto* toolbar_layout = new QVBoxLayout(toolbar);
    toolbar_layout->setContentsMargins(8, 6, 8, 6);
    toolbar_layout->setSpacing(5);

    auto* options_row = new QWidget(toolbar);
    auto* options_layout = new QHBoxLayout(options_row);
    options_layout->setContentsMargins(0, 0, 0, 0);
    options_layout->setSpacing(10);

    online_recalculation_check_ = new QCheckBox(QStringLiteral("Online recalculation"), options_row);
    infinite_precision_check_ = new QCheckBox(QStringLiteral("Arbitrary-precision arithmetic"), options_row);
    load_example_button_ = new QPushButton(QStringLiteral("Load example"), options_row);
    options_layout->addWidget(online_recalculation_check_);
    options_layout->addWidget(infinite_precision_check_);
    options_layout->addWidget(load_example_button_);
    options_layout->addStretch(1);
    toolbar_layout->addWidget(options_row);

    auto* coordinates_row = new QWidget(toolbar);
    auto* coordinates_layout = new QHBoxLayout(coordinates_row);
    coordinates_layout->setContentsMargins(0, 0, 0, 0);
    coordinates_layout->setSpacing(6);

    constexpr std::array point_names{"A", "B", "P"};
    constexpr std::array axis_names{"x", "y"};
    for (std::size_t point_index = 0; point_index < coordinate_inputs_.size(); ++point_index) {
        auto* point_label = new QLabel(QString::fromLatin1(point_names[point_index]) + QStringLiteral(":"), coordinates_row);
        point_label->setStyleSheet(QStringLiteral("font-weight: 600;"));
        coordinates_layout->addWidget(point_label);

        for (std::size_t axis_index = 0; axis_index < coordinate_inputs_[point_index].size(); ++axis_index) {
            coordinate_labels_[point_index][axis_index] = new QLabel(
                QString::fromLatin1(axis_names[axis_index]),
                coordinates_row
            );
            coordinate_inputs_[point_index][axis_index] = new QLineEdit(coordinates_row);
            coordinate_inputs_[point_index][axis_index]->setMinimumWidth(118);
            coordinate_inputs_[point_index][axis_index]->setPlaceholderText(
                QStringLiteral("integer_part.(period|repeats)tail")
            );
            coordinates_layout->addWidget(coordinate_labels_[point_index][axis_index]);
            coordinates_layout->addWidget(coordinate_inputs_[point_index][axis_index], 1);
        }
    }
    toolbar_layout->addWidget(coordinates_row);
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
    connect(load_example_button_, &QPushButton::clicked, this, [this] {
        if (handlers_.load_example) {
            handlers_.load_example();
        }
    });

    for (std::size_t point_index = 0; point_index < coordinate_inputs_.size(); ++point_index) {
        for (std::size_t axis_index = 0; axis_index < coordinate_inputs_[point_index].size(); ++axis_index) {
            connect(
                coordinate_inputs_[point_index][axis_index],
                &QLineEdit::textEdited,
                this,
                [this, point_index, axis_index](const QString& value) {
                    if (handlers_.coordinate_input_changed) {
                        const auto axis = axis_index == 0
                            ? presentation::orientation_predicate::CoordinateAxis::X
                            : presentation::orientation_predicate::CoordinateAxis::Y;
                        handlers_.coordinate_input_changed(point_index, axis, value.toStdString());
                    }
                }
            );
        }
    }

    draw(state_);
}

void OrientationPredicateCanvas::set_handler_add_point(PointAddedHandler handler) {
    handlers_.add_point = std::move(handler);
    return;
}

void OrientationPredicateCanvas::set_handler_remove_point(PointRemovedHandler handler) {
    handlers_.remove_point = std::move(handler);
    return;
}

void OrientationPredicateCanvas::set_handler_move_point(PointMovedHandler handler) {
    handlers_.move_point = std::move(handler);
    return;
}

void OrientationPredicateCanvas::set_handler_online_recalculation_changed(BooleanChangedHandler handler) {
    handlers_.online_recalculation_changed = std::move(handler);
    return;
}

void OrientationPredicateCanvas::set_handler_infinite_precision_changed(BooleanChangedHandler handler) {
    handlers_.infinite_precision_changed = std::move(handler);
    return;
}

void OrientationPredicateCanvas::set_handler_coordinate_input_changed(CoordinateInputChangedHandler handler) {
    handlers_.coordinate_input_changed = std::move(handler);
    return;
}

void OrientationPredicateCanvas::set_handler_load_example(LoadExampleHandler handler) {
    handlers_.load_example = std::move(handler);
    return;
}

void OrientationPredicateCanvas::draw(const OrientationPredicateViewState& state) {
    const bool precision_mode_changed = state_.infinite_precision_enabled != state.infinite_precision_enabled;
    const auto count_points = [](const auto& points) {
        return std::ranges::count_if(points, [](const auto& point) { return point.has_value(); });
    };
    const bool points_removed = count_points(state.points) < count_points(state_.points);
    state_ = state;

    {
        const QSignalBlocker blocker{online_recalculation_check_};
        online_recalculation_check_->setChecked(state_.online_recalculation);
    }
    {
        const QSignalBlocker blocker{infinite_precision_check_};
        infinite_precision_check_->setChecked(state_.infinite_precision_enabled);
    }

    for (std::size_t point_index = 0; point_index < coordinate_inputs_.size(); ++point_index) {
        for (std::size_t axis_index = 0; axis_index < coordinate_inputs_[point_index].size(); ++axis_index) {
            QLineEdit* input = coordinate_inputs_[point_index][axis_index];
            const std::string& current_text = state_.coordinate_inputs[point_index][axis_index];
            if (input->text().toStdString() != current_text) {
                const QSignalBlocker blocker{input};
                input->setText(as_qstring(current_text));
            }

            const bool enabled = state_.infinite_precision_enabled;
            input->setEnabled(enabled);
            coordinate_labels_[point_index][axis_index]->setEnabled(enabled);
            const std::string& error = state_.coordinate_input_errors[point_index][axis_index];
            if (error.empty()) {
                input->setStyleSheet({});
                input->setToolTip({});
            } else {
                input->setStyleSheet(
                    QStringLiteral("QLineEdit { border: 1px solid #d32f2f; background: #fff0f0; }")
                );
                input->setToolTip(as_qstring(error));
            }
        }
    }

    last_event_label_->setText(as_qstring(state_.last_event));
    double_state_label_->setText(QStringLiteral("Double: ") + as_qstring(state_.double_world_state));
    infinite_state_label_->setText(QStringLiteral("Infinite precision: ") + as_qstring(state_.infinite_world_state));
    infinite_separator_->setVisible(state_.infinite_precision_enabled);
    infinite_state_label_->setVisible(state_.infinite_precision_enabled);

    surface_->state_changed(state_.infinite_precision_enabled, points_removed);
    if (precision_mode_changed) {
        surface_->setFocus(Qt::OtherFocusReason);
    }
    return;
}

}
