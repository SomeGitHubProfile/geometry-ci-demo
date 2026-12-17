#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>

namespace geometry::presentation::orientation_predicate {
    enum class OrientationSide : std::int8_t {
        Right = -1,
        OnLine = 0,
        Left = 1
    };

    struct CanvasPoint {
        double x{};
        double y{};
    };

    struct PresentedPoint {
        CanvasPoint relative_position;
        std::string world_coordinates;
    };

    struct OrientationPredicateViewState {
        std::array<std::optional<PresentedPoint>, 3> points;
        std::uint64_t frame_revision{};

        std::array<std::string, 3> y_inputs;
        std::array<std::string, 3> y_input_errors;

        bool online_recalculation{true};
        bool infinite_precision_enabled{};
        bool has_double_result{};
        bool has_infinite_result{};

        OrientationSide effective_side{OrientationSide::OnLine};

        std::string last_event;
        std::string double_world_state;
        std::string infinite_world_state;
    };

    class OrientationPredicateView {
    public:
        using PointAddedHandler = std::function<void(CanvasPoint)>;
        using PointRemovedHandler = std::function<void(std::size_t)>;
        using PointMovedHandler = std::function<void(std::size_t, CanvasPoint)>;
        using BooleanChangedHandler = std::function<void(bool)>;
        using YInputChangedHandler = std::function<void(std::size_t, std::string)>;

        virtual ~OrientationPredicateView() = default;

        virtual void set_handler_add_point(PointAddedHandler handler) = 0;
        virtual void set_handler_remove_point(PointRemovedHandler handler) = 0;
        virtual void set_handler_move_point(PointMovedHandler handler) = 0;
        virtual void set_handler_online_recalculation_changed(BooleanChangedHandler handler) = 0;
        virtual void set_handler_infinite_precision_changed(BooleanChangedHandler handler) = 0;
        virtual void set_handler_y_input_changed(YInputChangedHandler handler) = 0;

        virtual void draw(const OrientationPredicateViewState& state) = 0;
    };
}
