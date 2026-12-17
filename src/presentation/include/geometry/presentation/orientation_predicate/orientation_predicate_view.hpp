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

enum class CoordinateAxis : std::uint8_t {
    X = 0,
    Y = 1
};

struct WorldPoint {
    std::string x;
    std::string y;
};

struct PresentedPoint {
    WorldPoint coordinates;
    std::string world_coordinates;
};

struct OrientationPredicateViewState {
    std::array<std::optional<PresentedPoint>, 3> points;
    std::array<std::array<std::string, 2>, 3> coordinate_inputs;
    std::array<std::array<std::string, 2>, 3> coordinate_input_errors;

    bool online_recalculation{true};
    bool infinite_precision_enabled{};
    bool has_double_result{};
    bool has_infinite_result{};
    OrientationSide double_side{OrientationSide::OnLine};
    OrientationSide infinite_side{OrientationSide::OnLine};

    std::string last_event;
    std::string double_world_state;
    std::string infinite_world_state;
};

class OrientationPredicateView {
public:
    using PointAddedHandler = std::function<void(WorldPoint)>;
    using PointRemovedHandler = std::function<void(std::size_t)>;
    using PointMovedHandler = std::function<void(std::size_t, WorldPoint)>;
    using BooleanChangedHandler = std::function<void(bool)>;
    using CoordinateInputChangedHandler = std::function<void(std::size_t, CoordinateAxis, std::string)>;
    using LoadExampleHandler = std::function<void()>;

    virtual ~OrientationPredicateView() = default;

    virtual void set_handler_add_point(PointAddedHandler handler) = 0;
    virtual void set_handler_remove_point(PointRemovedHandler handler) = 0;
    virtual void set_handler_move_point(PointMovedHandler handler) = 0;
    virtual void set_handler_online_recalculation_changed(BooleanChangedHandler handler) = 0;
    virtual void set_handler_infinite_precision_changed(BooleanChangedHandler handler) = 0;
    virtual void set_handler_coordinate_input_changed(CoordinateInputChangedHandler handler) = 0;
    virtual void set_handler_load_example(LoadExampleHandler handler) = 0;

    virtual void draw(const OrientationPredicateViewState& state) = 0;
};

}
