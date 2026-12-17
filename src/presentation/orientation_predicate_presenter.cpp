#include <geometry/presentation/orientation_predicate/orientation_predicate_presenter.hpp>

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <limits>
#include <optional>
#include <ranges>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

#include <geometry/maths/types/decimal.hpp>
#include <geometry/domain/algorithms/orientation_predicate.hpp>

namespace geometry::presentation::orientation_predicate {
namespace {

struct ExactPoint {
    Decimal<> x;
    Decimal<> y;
};

struct ParsedNumber {
    std::optional<Decimal<>> value;
    std::string error;

    [[nodiscard]] explicit operator bool() const noexcept {
        return value.has_value();
    }
};

[[nodiscard]] bool is_digits(std::string_view text) noexcept {
    return !text.empty() && std::ranges::all_of(text, [](char value) {
        return value >= '0' && value <= '9';
    });
}

[[nodiscard]] std::string point_name(std::size_t index) {
    constexpr std::array names{"A", "B", "P"};
    return names[index];
}

[[nodiscard]] std::string axis_name(CoordinateAxis axis) {
    return axis == CoordinateAxis::X ? "x" : "y";
}

[[nodiscard]] std::string orientation_text(OrientationSide side) {
    switch (side) {
        case OrientationSide::Left:
            return "Left (+1)";
        case OrientationSide::Right:
            return "Right (-1)";
        case OrientationSide::OnLine:
            return "On the line (0)";
    }
    return "Unknown";
}

[[nodiscard]] OrientationSide to_side(domain::algorithms::TurnOrientation orientation) noexcept {
    switch (orientation) {
        case domain::algorithms::TurnOrientation::CounterClockwise:
            return OrientationSide::Left;
        case domain::algorithms::TurnOrientation::Clockwise:
            return OrientationSide::Right;
        default:
            return OrientationSide::OnLine;
    }
}

[[nodiscard]] std::optional<std::size_t> parse_repeat_count(std::string_view text) noexcept {
    if (!is_digits(text)) {
        return std::nullopt;
    }

    // Only the first precision digits are materialized. Saturation prevents
    // enormous repetition counts from causing unbounded temporary allocations.
    constexpr std::size_t cap = Decimal<>::precision + 1;
    std::size_t result{};
    for (char character : text) {
        const std::size_t digit = static_cast<std::size_t>(character - '0');
        if (result > cap / 10 || (result == cap / 10 && digit > cap % 10)) {
            result = cap;
        } else {
            result = std::min(result * 10 + digit, cap);
        }
    }
    return result;
}

[[nodiscard]] ParsedNumber parse_number(std::string_view text) {
    if (text.empty()) {
        return {.value = std::nullopt, .error = "Value can't be empty"};
    }

    const std::size_t periodic_begin = text.find(".(");
    if (periodic_begin == std::string_view::npos) {
        try {
            return {.value = Decimal{text}, .error = {}};
        } catch (const std::exception& error) {
            return {.value = std::nullopt, .error = error.what()};
        }
    }

    const std::size_t separator = text.find('|', periodic_begin + 2);
    const std::size_t periodic_end = text.find(')', separator == std::string_view::npos
        ? periodic_begin + 2
        : separator + 1);

    if (separator == std::string_view::npos || periodic_end == std::string_view::npos) {
        return {
            .value = std::nullopt,
            .error = "Expected format: integer_part.(period|repeats)tail"
        };
    }

    const std::string_view integer_part = text.substr(0, periodic_begin);
    const std::string_view period = text.substr(periodic_begin + 2, separator - periodic_begin - 2);
    const std::string_view repeat_text = text.substr(separator + 1, periodic_end - separator - 1);
    const std::string_view remainder = text.substr(periodic_end + 1);

    const std::string_view integer_digits = integer_part.starts_with('-') || integer_part.starts_with('+')
        ? integer_part.substr(1)
        : integer_part;

    if (!is_digits(integer_digits)) {
        return {.value = std::nullopt, .error = "The integer part must contain digits"};
    }
    if (!is_digits(period)) {
        return {
            .value = std::nullopt,
            .error = "The period part must contain only digits and can't be empty"
        };
    }
    if (!remainder.empty() && !is_digits(remainder)) {
        return {.value = std::nullopt, .error = "The tail must contain only digits"};
    }

    const std::optional<std::size_t> repeat_count = parse_repeat_count(repeat_text);
    if (!repeat_count) {
        return {.value = std::nullopt, .error = "The number of repetitions must be a non-negative integer"};
    }
    if (*repeat_count == 0) {
        return {.value = std::nullopt, .error = "The number of repetitions must be greater than zero"};
    }

    std::string fractional_part;
    fractional_part.reserve(Decimal<>::precision);
    for (std::size_t repetition = 0;
         repetition < *repeat_count && fractional_part.size() < Decimal<>::precision;
         ++repetition) {
        const std::size_t remaining = Decimal<>::precision - fractional_part.size();
        fractional_part.append(period.substr(0, remaining));
    }

    if (fractional_part.size() < Decimal<>::precision) {
        fractional_part.append(remainder.substr(0, Decimal<>::precision - fractional_part.size()));
    }

    std::string expanded;
    expanded.reserve(integer_part.size() + fractional_part.size() + 1);
    expanded.append(integer_part);
    if (!fractional_part.empty()) {
        expanded.push_back('.');
        expanded.append(fractional_part);
    }

    try {
        return {.value = Decimal<>{expanded}, .error = {}};
    } catch (const std::exception& error) {
        return {.value = std::nullopt, .error = error.what()};
    }
}

[[nodiscard]] double to_double(const Decimal<>& value) noexcept {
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
        const std::size_t sign_offset = !text.empty() && (text.front() == '-' || text.front() == '+') ? 1 : 0;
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

[[nodiscard]] WorldPoint to_world_point(const ExactPoint& point) {
    return {.x = point.x.to_string(), .y = point.y.to_string()};
}

[[nodiscard]] std::string coordinates_text(const ExactPoint& point) {
    return "(" + point.x.to_string() + ", " + point.y.to_string() + ")";
}

[[nodiscard]] Decimal<> negative_power_of_ten(std::size_t exponent) {
    std::string value{"0."};
    value.append(exponent - 1, '0');
    value.push_back('1');
    return Decimal{value};
}

}

struct OrientationPredicatePresenter::Impl {
private:
    OrientationPredicateView& view_;
    std::vector<ExactPoint> points_;
    std::array<std::array<std::string, 2>, 3> coordinate_inputs_{{
        {{"0", "0"}},
        {{"0", "0"}},
        {{"0", "0"}}
    }};
    std::array<std::array<std::string, 2>, 3> coordinate_input_errors_{};

    bool online_recalculation_{true};
    bool infinite_precision_enabled_{};

    std::optional<domain::algorithms::TurnOrientation> double_result_;
    std::optional<domain::algorithms::TurnOrientation> infinite_result_;
    std::string last_event_{"Add points A, B and P"};

public:
    explicit Impl(OrientationPredicateView& view)
        : view_(view) {
        connect_handlers();
        publish();
    }

    ~Impl() {
        disconnect_handlers();
    }

private:
    void connect_handlers() {
        view_.set_handler_add_point([this](WorldPoint point) {
            add_point(std::move(point));
        });
        view_.set_handler_remove_point([this](std::size_t index) {
            remove_point(index);
        });
        view_.set_handler_move_point([this](std::size_t index, WorldPoint point) {
            move_point(index, std::move(point));
        });
        view_.set_handler_online_recalculation_changed([this](bool enabled) {
            set_online_recalculation(enabled);
        });
        view_.set_handler_infinite_precision_changed([this](bool enabled) {
            set_infinite_precision(enabled);
        });
        view_.set_handler_coordinate_input_changed(
            [this](std::size_t index, CoordinateAxis axis, std::string value) {
                set_coordinate_input(index, axis, std::move(value));
            }
        );
        view_.set_handler_load_example([this] {
            load_example();
        });
        return;
    }

    void disconnect_handlers() {
        view_.set_handler_add_point({});
        view_.set_handler_remove_point({});
        view_.set_handler_move_point({});
        view_.set_handler_online_recalculation_changed({});
        view_.set_handler_infinite_precision_changed({});
        view_.set_handler_coordinate_input_changed({});
        view_.set_handler_load_example({});
        return;
    }

    [[nodiscard]] static ExactPoint parse_world_point(const WorldPoint& point) {
        ParsedNumber x = parse_number(point.x);
        ParsedNumber y = parse_number(point.y);
        if (!x) {
            throw std::invalid_argument("x: " + x.error);
        }
        if (!y) {
            throw std::invalid_argument("y: " + y.error);
        }
        return {.x = std::move(*x.value), .y = std::move(*y.value)};
    }

    void set_status(std::string text) {
        last_event_ = std::move(text);
        return;
    }

    void sync_coordinate_inputs(std::size_t index) {
        coordinate_inputs_[index][0] = points_[index].x.to_string();
        coordinate_inputs_[index][1] = points_[index].y.to_string();
        coordinate_input_errors_[index] = {};
        return;
    }

    void add_point(const WorldPoint& world_point) {
        if (points_.size() == 3) {
            set_status("Cannot add points: A, B, and P are already defined");
            publish();
            return;
        }

        const std::size_t index = points_.size();
        try {
            points_.push_back(parse_world_point(world_point));
            sync_coordinate_inputs(index);
            set_status("Added point " + point_name(index));
        } catch (const std::exception& error) {
            set_status("Invalid input: " + std::string{error.what()});
        }

        recalculate();
        publish();
        return;
    }

    void remove_point(std::size_t index) {
        if (index >= points_.size()) {
            return;
        }

        const std::string removed_name = point_name(index);
        points_.erase(points_.begin() + static_cast<std::ptrdiff_t>(index));
        for (std::size_t i = 0; i < 3; ++i) {
            if (i < points_.size()) {
                sync_coordinate_inputs(i);
            } else {
                coordinate_inputs_[i] = {{"0", "0"}};
                coordinate_input_errors_[i] = {};
            }
        }

        set_status("Removed point " + removed_name);
        recalculate();
        publish();
        return;
    }

    void move_point(std::size_t index, WorldPoint world_point) {
        if (index >= points_.size()) {
            return;
        }

        try {
            points_[index] = parse_world_point(world_point);
            sync_coordinate_inputs(index);
            set_status("Moved point " + point_name(index));
        } catch (const std::exception& error) {
            set_status("Invalid input: " + std::string{error.what()});
        }

        recalculate();
        publish();
        return;
    }

    void set_online_recalculation(bool enabled) {
        online_recalculation_ = enabled;
        set_status(enabled ? "Enabled online recalculation" : "Disabled online recalculation");
        recalculate();
        publish();
        return;
    }

    void set_infinite_precision(bool enabled) {
        if (infinite_precision_enabled_ == enabled) {
            return;
        }

        infinite_precision_enabled_ = enabled;
        if (!enabled) {
            infinite_result_.reset();
        }

        set_status(enabled ? "Enabled arbitrary-precision arithmetic" : "Disabled arbitrary-precision arithmetic");
        recalculate();
        publish();
        return;
    }

    void set_coordinate_input(std::size_t index, CoordinateAxis axis, std::string value) {
        if (index >= coordinate_inputs_.size()) {
            return;
        }

        const std::size_t axis_index = static_cast<std::size_t>(axis);
        coordinate_inputs_[index][axis_index] = std::move(value);
        ParsedNumber parsed = parse_number(coordinate_inputs_[index][axis_index]);
        if (!parsed) {
            coordinate_input_errors_[index][axis_index] = parsed.error;
            set_status(
                "Invalid input (" + point_name(index) + "." + axis_name(axis) + "): " + parsed.error
            );
            publish();
            return;
        }

        coordinate_input_errors_[index][axis_index].clear();
        if (index < points_.size()) {
            if (axis == CoordinateAxis::X) {
                points_[index].x = std::move(*parsed.value);
            } else {
                points_[index].y = std::move(*parsed.value);
            }
        }

        set_status("Coordinates changed: " + point_name(index) + "." + axis_name(axis));
        recalculate();
        publish();
        return;
    }

    void load_example() {
        const Decimal<> epsilon = negative_power_of_ten(162);
        points_.clear();
        points_.push_back({.x = Decimal<>{"0"}, .y = Decimal<>{"0"}});
        points_.push_back({.x = epsilon, .y = Decimal<>{"0"}});
        points_.push_back({.x = Decimal<>{"0"}, .y = epsilon});

        for (std::size_t i = 0; i < points_.size(); ++i) {
            sync_coordinate_inputs(i);
        }
        for (std::size_t i = points_.size(); i < 3; ++i) {
            coordinate_inputs_[i] = {{"0", "0"}};
            coordinate_input_errors_[i] = {};
        }

        infinite_precision_enabled_ = true;
        set_status("Loaded example: Double = 0, Decimal = L");
        recalculate();
        publish();
        return;
    }

    void recalculate() {
        if (points_.size() < 3) {
            double_result_.reset();
            infinite_result_.reset();
            return;
        }
        if (!online_recalculation_) {
            return;
        }

        const ExactPoint& begin = points_[0];
        const ExactPoint& end = points_[1];
        const ExactPoint& target = points_[2];

        const maths::types::Point2D double_begin{
            to_double(begin.x), to_double(begin.y)
        };
        const maths::types::Point2D double_end{
            to_double(end.x), to_double(end.y)
        };
        const maths::types::Point2D double_target{
            to_double(target.x), to_double(target.y)
        };
        double_result_ = domain::algorithms::orientation_predicate(double_begin, double_end, double_target);

        if (infinite_precision_enabled_) {
            const maths::types::Point2D<Decimal<>> exact_begin{begin.x, begin.y};
            const maths::types::Point2D<Decimal<>> exact_end{end.x, end.y};
            const maths::types::Point2D<Decimal<>> exact_target{target.x, target.y};
            infinite_result_ = domain::algorithms::orientation_predicate(exact_begin, exact_end, exact_target);
        } else {
            infinite_result_.reset();
        }
        return;
    }

    void publish() {
        OrientationPredicateViewState state;
        state.online_recalculation = online_recalculation_;
        state.infinite_precision_enabled = infinite_precision_enabled_;
        state.last_event = last_event_;
        state.coordinate_inputs = coordinate_inputs_;
        state.coordinate_input_errors = coordinate_input_errors_;

        for (std::size_t i = 0; i < points_.size(); ++i) {
            state.points[i] = PresentedPoint{
                .coordinates = to_world_point(points_[i]),
                .world_coordinates = coordinates_text(points_[i])
            };
        }

        if (double_result_) {
            state.has_double_result = true;
            state.double_side = to_side(*double_result_);
            state.double_world_state = orientation_text(state.double_side);
            if (!online_recalculation_) {
                state.double_world_state += " (last calculation)";
            }
        } else {
            state.double_world_state = points_.size() < 3
                ? "Three points are expected"
                : "Recalculation suspended";
        }

        if (infinite_result_) {
            state.has_infinite_result = true;
            state.infinite_side = to_side(*infinite_result_);
            state.infinite_world_state = orientation_text(state.infinite_side);
            if (!online_recalculation_) {
                state.infinite_world_state += " (last calculation)";
            }
        } else {
            state.infinite_world_state = points_.size() < 3
                ? "Three points are expected"
                : online_recalculation_ ? "Not calculated" : "Recalculation suspended";
        }

        view_.draw(state);
        return;
    }
};

OrientationPredicatePresenter::OrientationPredicatePresenter(OrientationPredicateView& view)
    : impl_(std::make_unique<Impl>(view)) {}

OrientationPredicatePresenter::~OrientationPredicatePresenter() = default;

}
