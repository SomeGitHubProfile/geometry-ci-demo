#pragma once

#include <QMouseEvent>
#include <QPainter>
#include <QWidget>

#include <geometry/maths/types/point2d.hpp>

using geometry::maths::types::Point2D;
using geometry::maths::types::Vector2D;

namespace geometry::ui::utils::coordinate_plane_canvas {
    struct Color {
        QColor pen_color{};
        QColor brush_color{};

        Color() = default;

        explicit Color(const QColor& color) : pen_color{color}, brush_color{color} {}
        explicit Color(const QColor& pen_color, const QColor& brush_color) : pen_color{pen_color}, brush_color{brush_color} {}
    };

    struct PointSettings {
        Color color{};
        double radius{};
    };

    struct GridSettings {
        double step{50};
        unsigned char sublines{4};
        double axis_width{1.5};
        QColor minor_color{0xe5e5e5};
        QColor major_color{0xd2d2d2};
        QColor axis_color{0x969696};
    };

    struct TooltipSettings {
        unsigned char padding = 5;
        unsigned char margin = 8;
        double background_rect_corner_radius = 4.0;
        unsigned char background_rect_alpha = 220;
        unsigned char display_precision = 0;
    };

    struct CanvasSettings final {
        QColor background_color{0xe7f6fd};
        double scroll_speed{0.3};
        PointSettings point{
            .color = Color{Qt::black},
            .radius = 5
        };
        PointSettings dragged_point{
            .color = Color{Qt::black, 0xff0033u},
            .radius = 7
        };
        PointSettings hovered_point{
            .color = Color{Qt::black, 0xff9900u},
            .radius = 7
        };
        TooltipSettings tooltip{};
        GridSettings grid{};
    };

    struct ActivePoint final {
        enum class Types : int {
            Dragging,
            Hovered
        };

        size_t index;
        Types type;
        Vector2D<> dragging_offset{};
    };

    class CoordinatePlaneCanvas : public QWidget {
    public:
        using PointAddRequestedHandler = std::function<void(const Point2D<>&)>;
        using PointMoveRequestedHandler = std::function<void(size_t, const Point2D<>&)>;
        using PointDeleteRequestedHandler = std::function<void(size_t)>;

    protected:
        CanvasSettings settings_{};

        std::vector<Point2D<>> points_{};
        std::optional<ActivePoint> active_point_{};
        QPointF scroll_offset_{0, 0};

        PointAddRequestedHandler point_add_requested_handler_{};
        PointMoveRequestedHandler point_move_requested_handler_{};
        PointDeleteRequestedHandler point_delete_requested_handler_{};

    public:
        explicit CoordinatePlaneCanvas(QWidget* parent = nullptr, const CanvasSettings& settings = {});

    private:
        void request_point_add(const Point2D<>& point) const;
        void request_point_move(size_t index, const Point2D<>& new_position) const;
        void request_point_delete(size_t index) const;

    protected:
        [[nodiscard]] virtual  Point2D<> screen_to_world(const QPointF& position) const;
        [[nodiscard]] virtual QPointF world_to_screen(const Point2D<>& point) const;

        [[nodiscard]] virtual std::optional<size_t> find_nearest_point(const Point2D<>& point, double radius) const;
        [[nodiscard]] virtual std::optional<size_t> find_nearest_point(const Point2D<>& point) const;

        [[nodiscard]] virtual bool is_dragging() const;
        [[nodiscard]] virtual bool is_hovering() const;
        [[nodiscard]] virtual PointSettings get_active_point_settings() const;

        virtual void set_up_drawing(QPainter& painter) const;
        virtual void draw_screen_point(QPainter& painter, const QPointF& point, double radius) const;
        virtual void draw_world_point(QPainter& painter, const Point2D<>& point, double radius) const;
        virtual void draw_background(QPainter& painter) const;
        virtual void draw_grid(QPainter& painter) const;
        virtual void draw_points(QPainter& painter) const;
        virtual void draw_active_point(QPainter& painter) const;
        virtual void draw_tooltip(QPainter& painter, const Point2D<>& point, double point_radius) const;
        virtual void draw_active_point_tooltip(QPainter& painter) const;

        virtual void handle_left_click(const Point2D<>& position);
        virtual void handle_right_click(const Point2D<>& position);
        virtual void handle_hover(const Point2D<>& position);

        virtual void handle_mouse_press_event(QMouseEvent* event);
        virtual void handle_mouse_release_event(QMouseEvent* event);
        virtual void handle_mouse_move_event(QMouseEvent* event);
        virtual void handle_leave_event(QEvent* event);
        virtual void handle_wheel_event(QWheelEvent* event);
        virtual void paint(QPaintEvent* event);

        void mousePressEvent(QMouseEvent* event) override;
        void mouseReleaseEvent(QMouseEvent* event) override;
        void mouseMoveEvent(QMouseEvent* event) override;
        void leaveEvent(QEvent* event) override;
        void wheelEvent(QWheelEvent* event) override;
        void paintEvent(QPaintEvent*) override;

    public:
        virtual void set_points(std::span<const Point2D<>> points);
        virtual void set_point_add_requested_handler(PointAddRequestedHandler handler);
        virtual void set_point_move_requested_handler(PointMoveRequestedHandler handler);
        virtual void set_point_delete_requested_handler(PointDeleteRequestedHandler handler);
    };
}
