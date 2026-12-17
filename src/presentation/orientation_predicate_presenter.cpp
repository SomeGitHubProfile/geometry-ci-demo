#include <geometry/presentation/orientation_predicate/orientation_predicate_presenter.hpp>

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <exception>
#include <cstddef>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

#include <geometry/maths/types/decimal.hpp>
#include <geometry/domain/algorithms/orientation_predicate.hpp>

namespace geometry::presentation::orientation_predicate {
    namespace {
        enum class PointSlot : std::size_t {
            Begin = 0,
            End = 1,
            Target = 2
        };

        struct ParsedNumber {
            std::optional<Decimal<>> value;
            std::string error;

            [[nodiscard]] explicit operator bool() const noexcept {
                return value.has_value();
            }
        };

        [[nodiscard]] bool is_digits(std::string_view text) noexcept {
            return !text.empty() && std::ranges::all_of(text, [](const char value) {
                return value >= '0' && value <= '9';
            });
        }

        [[nodiscard]] std::string point_name(const std::size_t index) {
            constexpr std::array names{"A", "B", "P"};
            return names[index];
        }

        [[nodiscard]] std::string orientation_text(const OrientationSide side) {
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

        [[nodiscard]] OrientationSide to_side(const domain::algorithms::TurnOrientation orientation) noexcept {
            switch (orientation) {
                case domain::algorithms::TurnOrientation::CounterClockwise:
                    return OrientationSide::Left;
                case domain::algorithms::TurnOrientation::Clockwise:
                    return OrientationSide::Right;
                default:
                    return OrientationSide::OnLine;
            }
        }

        [[nodiscard]] std::optional<std::size_t> parse_repeat_count(const std::string_view text) noexcept {
            if (!is_digits(text)) {
                return std::nullopt;
            }

            // Values larger than the required precision are equivalent for expansion:
            // only the first Decimal<>::precision fractional digits are materialized.
            constexpr std::size_t cap = Decimal<>::precision + 1;
            std::size_t result{};
            for (const char character : text) {
                if (
                    const auto digit = static_cast<std::size_t>(character - '0');
                    result > cap / 10 || (result == cap / 10 && digit > cap % 10)
                ) {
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
                    return {.value = Decimal<>{text}, .error = {}};
                } catch (const std::exception& error) {
                    return {.value = std::nullopt, .error = error.what()};
                }
            }

            const std::size_t separator = text.find('|', periodic_begin + 2);
            const std::size_t periodic_end = text.find(')', separator == std::string_view::npos
                ? periodic_begin + 2
                : separator + 1);

            if (separator == std::string_view::npos || periodic_end == std::string_view::npos) {
                return {.value = std::nullopt, .error = "Expected format: integer_part.(period|repeats)tail"};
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
                return {.value = std::nullopt, .error = "The period part must contain only digits and can't be empty"};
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

            for (
                std::uint64_t repetition = 0;
                 repetition < *repeat_count && fractional_part.size() < Decimal<>::precision;
                 ++repetition
            ) {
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

        [[nodiscard]] std::string double_to_plain_decimal(const double value) {
            if (!std::isfinite(value)) {
                return "0";
            }

            if (value == 0.0) {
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
            int exponent = 0;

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
            for (const char character : token) {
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

        [[nodiscard]] Decimal<> exact_from_double(double value) {
            return Decimal{double_to_plain_decimal(value)};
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
    }

    struct OrientationPredicatePresenter::Impl {
    private:
        struct ExactPoint {
            Decimal<> x;
            Decimal<> y;
        };

        OrientationPredicateView& view_;
        Decimal<> frame_origin_x_{"10000000000000000"};
        Decimal<> frame_origin_y_{"10000000000000000"};
        std::uint64_t frame_revision_{};
        std::vector<ExactPoint> points_;

        std::array<std::string, 3> y_inputs_{
            "10000000000000000",
            "10000000000000001",
            "10000000000000003"
        };
        std::array<std::string, 3> y_input_errors_;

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
            view_.set_handler_add_point([this](const CanvasPoint point) {
                add_point(point);
            });
            view_.set_handler_remove_point([this](const std::size_t index) {
                remove_point(index);
            });
            view_.set_handler_move_point([this](const std::size_t index, const CanvasPoint point) {
                move_point(index, point);
            });
            view_.set_handler_online_recalculation_changed([this](const bool enabled) {
                set_online_recalculation(enabled);
            });
            view_.set_handler_infinite_precision_changed([this](const bool enabled) {
                set_infinite_precision(enabled);
            });
            view_.set_handler_y_input_changed([this](const std::size_t index, std::string value) {
                set_y_input(index, std::move(value));
            });
        }

        void disconnect_handlers() const {
            view_.set_handler_add_point({});
            view_.set_handler_remove_point({});
            view_.set_handler_move_point({});
            view_.set_handler_online_recalculation_changed({});
            view_.set_handler_infinite_precision_changed({});
            view_.set_handler_y_input_changed({});
        }

        [[nodiscard]] ExactPoint to_world_point(const CanvasPoint point) const {
            return {
                .x = frame_origin_x_ + exact_from_double(point.x),
                .y = frame_origin_y_ + exact_from_double(point.y)
            };
        }

        [[nodiscard]] CanvasPoint to_canvas_point(const ExactPoint& point) const noexcept {
            return {
                .x = to_double(point.x - frame_origin_x_),
                .y = to_double(point.y - frame_origin_y_)
            };
        }

        [[nodiscard]] static std::string coordinates_text(const ExactPoint& point) {
            return "(" + point.x.to_string() + ", " + point.y.to_string() + ")";
        }

        void set_status(std::string text) {
            last_event_ = std::move(text);
        }

        void add_point(const CanvasPoint canvas_point) {
            if (points_.size() == 3) {
                set_status("Cannot add points: A, B, and P are already defined");
                publish();
                return;
            }

            const std::size_t index = points_.size();
            ExactPoint point = to_world_point(canvas_point);
            bool input_is_valid = true;

            if (infinite_precision_enabled_) {
                if (auto [value, error] = parse_number(y_inputs_[index])) {
                    point.y = std::move(*value);
                    y_input_errors_[index].clear();
                } else {
                    input_is_valid = false;
                    y_input_errors_[index] = error;
                    set_status("Invalid input (" + point_name(index) + ".y): " + error);
                }
            }

            if (points_.empty()) {
                frame_origin_x_ = point.x;
                frame_origin_y_ = point.y;
                ++frame_revision_;
            }

            points_.push_back(std::move(point));
            if (input_is_valid) {
                set_status("Added point " + point_name(index));
            }

            recalculate();
            publish();
        }

        void remove_point(const std::size_t index) {
            if (index >= points_.size()) {
                return;
            }

            const std::string removed_name = point_name(index);
            points_.erase(points_.begin() + static_cast<std::ptrdiff_t>(index));
            double_result_.reset();
            infinite_result_.reset();

            if (index == 0 && !points_.empty()) {
                rebase_to_first_point();
            } else if (points_.empty()) {
                reset_frame_origin();
            }

            y_input_errors_.fill({});
            for (std::size_t i = 0; i < points_.size(); ++i) {
                y_inputs_[i] = points_[i].y.to_string();
            }

            set_status("Removed point " + removed_name);
            recalculate();
            publish();
        }

        void move_point(const std::size_t index, const CanvasPoint canvas_point) {
            if (index >= points_.size()) {
                return;
            }

            ExactPoint point = to_world_point(canvas_point);
            points_[index] = std::move(point);
            y_inputs_[index] = points_[index].y.to_string();
            y_input_errors_[index].clear();
            set_status("Moved point " + point_name(index));

            recalculate();
            publish();
        }

        void set_online_recalculation(bool enabled) {
            online_recalculation_ = enabled;
            set_status(enabled
                ? "Enabled online recalculation"
                : "Disabled online recalculation");
            recalculate();
            publish();
        }

        void set_infinite_precision(bool enabled) {
            infinite_precision_enabled_ = enabled;
            infinite_result_.reset();

            std::optional<std::string> first_input_error;
            if (enabled) {
                for (std::size_t i = 0; i < points_.size(); ++i) {
                    if (ParsedNumber parsed = parse_number(y_inputs_[i])) {
                        points_[i].y = std::move(*parsed.value);
                        y_input_errors_[i].clear();
                    } else {
                        y_input_errors_[i] = parsed.error;
                        if (!first_input_error) {
                            first_input_error = "Invalid input (" + point_name(i) + ".y): " + parsed.error;
                        }
                    }
                }
                if (!points_.empty()) {
                    rebase_to_first_point();
                }
            }

            if (first_input_error) {
                set_status(std::move(*first_input_error));
            } else {
                set_status(enabled
                    ? "Enabled arbitrary-precision arithmetic"
                    : "Disabled arbitrary-precision arithmetic");
            }

            recalculate();
            publish();
        }

        void set_y_input(const std::size_t index, std::string value) {
            if (index >= y_inputs_.size()) {
                return;
            }

            y_inputs_[index] = std::move(value);
            ParsedNumber parsed = parse_number(y_inputs_[index]);

            if (!parsed) {
                y_input_errors_[index] = parsed.error;
                set_status("Invalid input (" + point_name(index) + ".y): " + parsed.error);
                publish();
                return;
            }

            y_input_errors_[index].clear();
            if (index < points_.size()) {
                points_[index].y = std::move(*parsed.value);
                if (index == 0) {
                    rebase_to_first_point();
                }
            }

            set_status("Changed value " + point_name(index) + ".y");
            recalculate();
            publish();
        }

        void rebase_to_first_point() {
            frame_origin_x_ = points_.front().x;
            frame_origin_y_ = points_.front().y;
            ++frame_revision_;
        }

        void reset_frame_origin() {
            frame_origin_x_ = Decimal{"10000000000000000"};
            frame_origin_y_ = Decimal{"10000000000000000"};
            ++frame_revision_;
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

            const auto& begin = points_[0];
            const auto& end = points_[1];
            const auto& target = points_[2];

            const maths::types::Point2D<double> double_begin{
                to_double(begin.x), to_double(begin.y)
            };
            const maths::types::Point2D<double> double_end{
                to_double(end.x), to_double(end.y)
            };
            const maths::types::Point2D<double> double_target{
                to_double(target.x), to_double(target.y)
            };

            double_result_ = domain::algorithms::orientation_predicate(double_begin, double_end, double_target);

            if (infinite_precision_enabled_) {
                const maths::types::Point2D<Decimal<>> exact_begin{
                    begin.x, begin.y
                };
                const maths::types::Point2D<Decimal<>> exact_end{
                    end.x, end.y
                };
                const maths::types::Point2D<Decimal<>> exact_target{
                    target.x, target.y
                };

                infinite_result_ = domain::algorithms::orientation_predicate(exact_begin, exact_end, exact_target);
            } else {
                infinite_result_.reset();
            }
        }

        void publish() const {
            OrientationPredicateViewState state;
            state.frame_revision = frame_revision_;
            state.online_recalculation = online_recalculation_;
            state.infinite_precision_enabled = infinite_precision_enabled_;
            state.last_event = last_event_;

            for (std::size_t i = 0; i < points_.size(); ++i) {
                state.points[i] = PresentedPoint{
                    .relative_position = to_canvas_point(points_[i]),
                    .world_coordinates = coordinates_text(points_[i])
                };
            }

            state.y_inputs = y_inputs_;
            state.y_input_errors = y_input_errors_;

            if (double_result_) {
                state.has_double_result = true;
                state.double_world_state = orientation_text(to_side(*double_result_));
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
                state.infinite_world_state = orientation_text(to_side(*infinite_result_));
                if (!online_recalculation_) {
                    state.infinite_world_state += " (last calculation)";
                }
            } else {
                state.infinite_world_state = points_.size() < 3
                    ? "Three points are expected"
                    : online_recalculation_ ? "Not calculated" : "Recalculation suspended";
            }

            if (infinite_precision_enabled_ && infinite_result_) {
                state.effective_side = to_side(*infinite_result_);
            } else if (double_result_) {
                state.effective_side = to_side(*double_result_);
            } else {
                state.effective_side = OrientationSide::OnLine;
            }

            view_.draw(state);
        }
    };

    OrientationPredicatePresenter::OrientationPredicatePresenter(OrientationPredicateView& view)
        : impl_(std::make_unique<Impl>(view)) {}

    OrientationPredicatePresenter::~OrientationPredicatePresenter() = default;
}
