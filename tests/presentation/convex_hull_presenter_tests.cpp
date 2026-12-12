#include <catch2/catch_test_macros.hpp>

#include <geometry/presentation/convex_hull/convex_hull_presenter.hpp>

#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <geometry/application/convex_hull/convex_hull_use_case.hpp>

using geometry::maths::types::Point2D;
using namespace geometry::presentation::convex_hull;

namespace {
    class ConvexHullViewMock final : public ConvexHullView {
        std::vector<Point2D<>> displayed_points_{};
        std::vector<Point2D<>> displayed_hull_{};
        bool displayed_compute_on_point_added_state_{};
        std::string displayed_status_{};

        PointAddRequestedHandler point_add_requested_handler_{};
        PointMoveRequestedHandler point_move_requested_handler_{};
        PointDeleteRequestedHandler point_delete_requested_handler_{};
        ActionHandler compute_requested_handler_{};
        ActionHandler clear_requested_handler_{};
        ActionHandler toggle_compute_on_point_added_requested_handler_{};

    public:
        ConvexHullViewMock() = default;
        ConvexHullViewMock(const ConvexHullViewMock&) = delete;
        ConvexHullViewMock& operator=(const ConvexHullViewMock&) = delete;
        ~ConvexHullViewMock() override = default;

    private:
        void request_point_add(const Point2D<> point) {
            if (point_add_requested_handler_) {
                point_add_requested_handler_(point);
            }
        }

        void request_compute() {
            if (compute_requested_handler_) {
                compute_requested_handler_();
            }
        }

        void request_clear() {
            if (clear_requested_handler_) {
                clear_requested_handler_();
            }
        }

    public:
        void set_point_add_requested_handler(PointAddRequestedHandler handler) override {
            point_add_requested_handler_ = std::move(handler);
        }

        void set_point_move_requested_handler(PointMoveRequestedHandler handler) override {
            point_move_requested_handler_ = std::move(handler);
        }

        void set_point_delete_requested_handler(PointDeleteRequestedHandler handler) override {
            point_delete_requested_handler_ = std::move(handler);
        }

        void set_compute_requested_handler(ActionHandler handler) override {
            compute_requested_handler_ = std::move(handler);
        }

        void set_clear_requested_handler(ActionHandler handler) override {
            clear_requested_handler_ = std::move(handler);
        }

        void set_toggle_compute_on_point_added_requested_handler(ActionHandler handler) override {
            toggle_compute_on_point_added_requested_handler_ = std::move(handler);
        }

        void display_points(std::span<const Point2D<>> points) override {
            displayed_points_.assign(points.begin(), points.end());
        }

        void display_hull(std::span<const Point2D<>> hull) override {
            displayed_hull_.assign(hull.begin(), hull.end());
        }

        void display_compute_on_point_added_state(const bool state) override {
            displayed_compute_on_point_added_state_ = state;
        }

        void display_status(std::string status) override {
            displayed_status_ = std::move(status);
        }

        [[nodiscard]] const auto& displayed_points() const noexcept {
            return displayed_points_;
        }

        [[nodiscard]] const auto& displayed_hull() const noexcept {
            return displayed_hull_;
        }

        [[nodiscard]] const std::string& status() const noexcept {
            return displayed_status_;
        }

        [[nodiscard]] bool has_point_handler() const noexcept {
            return static_cast<bool>(point_add_requested_handler_);
        }

        void add_point(const Point2D<> point) {
            request_point_add(point);
        }

        void compute() {
            request_compute();
        }

        void clear() {
            request_clear();
        }
    };

    class ConvexHullUseCaseMock final : public geometry::application::ConvexHullUseCase {
        std::vector<Point2D<>> result_;
        bool should_throw_{};

        mutable std::size_t calls_{};
        mutable std::vector<Point2D<>> received_points_;

    public:
        static constexpr std::string error_message = "Mock failure";

        explicit ConvexHullUseCaseMock(std::vector<Point2D<>> result, const bool should_throw = false)
            : result_{std::move(result)}
            , should_throw_{should_throw}
        {}

        ConvexHullUseCaseMock(const ConvexHullUseCaseMock&) = delete;
        ConvexHullUseCaseMock& operator=(const ConvexHullUseCaseMock&) = delete;
        ~ConvexHullUseCaseMock() override = default;

        [[nodiscard]] std::vector<Point2D<>> execute(std::span<const Point2D<>> points) const override {
            ++calls_;
            received_points_.assign(points.begin(), points.end());

            if (should_throw_) {
                throw std::runtime_error{error_message};
            }

            return result_;
        }

        [[nodiscard]] std::size_t calls() const noexcept {
            return calls_;
        }

        [[nodiscard]] const auto& received_points() const noexcept {
            return received_points_;
        }
    };
}

TEST_CASE("Presenter initializes the view") {
    ConvexHullViewMock view;
    const ConvexHullUseCaseMock use_case{{}};

    ConvexHullPresenter presenter{view, use_case};

    REQUIRE(view.displayed_points().empty());
    REQUIRE(view.displayed_hull().empty());
    REQUIRE(view.status() == "Click in the canvas to add points.");
}

TEST_CASE("Presenter adds points to the view state") {
    ConvexHullViewMock view;
    const std::vector<Point2D<>> expected{
        {1.0, 2.0},
        {3.0, 4.0}
    };
    const ConvexHullUseCaseMock use_case{expected};

    ConvexHullPresenter presenter{view, use_case};

    for (const auto& point : expected) {
        view.add_point(point);
    }

    REQUIRE(view.displayed_points() == expected);
    REQUIRE(view.displayed_hull().empty());
}

TEST_CASE("Presenter calls the application use case") {
    ConvexHullViewMock view;
    const std::vector<Point2D<>> expected_hull{
        {0.0, 0.0},
        {1.0, 0.0},
        {0.0, 1.0}
    };
    const ConvexHullUseCaseMock use_case{expected_hull};

    ConvexHullPresenter presenter{
        view,
        use_case
    };

    view.add_point(Point2D{0.0, 1.0});
    view.add_point(Point2D{0.0, 0.0});
    view.add_point(Point2D{1.0, 0.0});
    view.compute();

    REQUIRE(use_case.calls() == 1);
    REQUIRE(use_case.received_points() == view.displayed_points());
    REQUIRE(view.displayed_hull() == expected_hull);
    REQUIRE(view.status() == "Convex hull vertices: 3");
}

TEST_CASE("Presenter clears the view") {
    ConvexHullViewMock view;
    const ConvexHullUseCaseMock use_case{{
        {0.0, 0.0},
        {1.0, 0.0},
        {0.0, 1.0}
    }};

    ConvexHullPresenter presenter{view, use_case};

    view.add_point(Point2D{0.0, 0.0});
    view.compute();
    view.clear();

    REQUIRE(view.displayed_points().empty());
    REQUIRE(view.displayed_hull().empty());
    REQUIRE(view.status() == "Canvas cleared.");
}

TEST_CASE("Presenter reports an application error") {
    ConvexHullViewMock view;
    const ConvexHullUseCaseMock use_case{{}, true};

    ConvexHullPresenter presenter{view, use_case};

    view.add_point(Point2D{0.0, 0.0});
    view.compute();

    REQUIRE(view.displayed_hull().empty());
    REQUIRE(view.status() == ConvexHullUseCaseMock::error_message);
}

TEST_CASE("Presenter disconnects handlers on destruction") {
    ConvexHullViewMock view;

    {
        const ConvexHullUseCaseMock use_case{{}};
        ConvexHullPresenter presenter{view, use_case};

        REQUIRE(view.has_point_handler());
    }

    REQUIRE_FALSE(view.has_point_handler());
}
