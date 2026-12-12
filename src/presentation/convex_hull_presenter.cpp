#include <geometry/presentation/convex_hull/convex_hull_presenter.hpp>

#include <exception>
#include <functional>
#include <string>

geometry::presentation::convex_hull::ConvexHullPresenter::ConvexHullPresenter(
    ConvexHullView& view,
    const application::ConvexHullUseCase& use_case
) : view_{view}, use_case_{use_case} {
    view_.set_point_add_requested_handler(std::bind_front(&ConvexHullPresenter::on_point_add_requested, this));
    view_.set_point_move_requested_handler(std::bind_front(&ConvexHullPresenter::on_point_move_requested, this));
    view_.set_point_delete_requested_handler(std::bind_front(&ConvexHullPresenter::on_point_delete_requested, this));
    view_.set_compute_requested_handler(std::bind_front(&ConvexHullPresenter::on_compute_requested, this));
    view_.set_clear_requested_handler(std::bind_front(&ConvexHullPresenter::on_clear_requested, this));
    view_.set_toggle_compute_on_point_added_requested_handler(std::bind_front(&ConvexHullPresenter::on_toggle_compute_on_point_added_requested, this));

    view_.display_points(points_);
    view_.display_hull(convex_hull_);
    view_.display_compute_on_point_added_state(compute_on_point_added_);
    view_.display_status("Click in the canvas to add points.");
}

geometry::presentation::convex_hull::ConvexHullPresenter::~ConvexHullPresenter() {
    view_.set_point_add_requested_handler({});
    view_.set_point_move_requested_handler({});
    view_.set_point_delete_requested_handler({});
    view_.set_compute_requested_handler({});
    view_.set_clear_requested_handler({});
    view_.set_toggle_compute_on_point_added_requested_handler({});
}

void geometry::presentation::convex_hull::ConvexHullPresenter::on_points_updated(const std::string& message) {
    view_.display_points(points_);
    actual_convex_hull = false;

    if (compute_on_point_added_) {
        on_compute_requested();
    } else {
        convex_hull_.clear();
        view_.display_hull(convex_hull_);
        view_.display_status(message);
    }
}

void geometry::presentation::convex_hull::ConvexHullPresenter::on_point_add_requested(const maths::types::Point2D<>& point) {
    points_.push_back(point);
    on_points_updated("Point added. Compute the hull to update the boundary.");
}

void geometry::presentation::convex_hull::ConvexHullPresenter::on_point_move_requested(const size_t index, const maths::types::Point2D<>& new_position) {
    if (index >= points_.size()) {
        view_.display_status("Error: attempted to move unexisting point.");
        return;
    }

    points_[index] = new_position;
    on_points_updated("Point moved. Compute the hull to update the boundary.");
}

void geometry::presentation::convex_hull::ConvexHullPresenter::on_point_delete_requested(const size_t index) {
    if (index >= points_.size()) {
        view_.display_status("Error: attempted to delete unexisting point.");
        return;
    }

    points_.erase(points_.begin() + static_cast<std::ptrdiff_t>(index));
    on_points_updated("Point deleted. Compute the hull to update the boundary.");
}

void geometry::presentation::convex_hull::ConvexHullPresenter::on_compute_requested() {
    if (actual_convex_hull) {
        return;
    }

    try {
        convex_hull_ = use_case_.execute(points_);
        view_.display_status("Convex hull vertices: " + std::to_string(convex_hull_.size()));
    } catch (const std::exception& error) {
        convex_hull_.clear();
        view_.display_status(error.what());
    }
    view_.display_hull(convex_hull_);
    actual_convex_hull = true;
}

void geometry::presentation::convex_hull::ConvexHullPresenter::on_clear_requested() {
    points_.clear();
    convex_hull_.clear();

    view_.display_points(points_);
    view_.display_hull(convex_hull_);
    view_.display_status("Canvas cleared.");
    actual_convex_hull = true;
}

void geometry::presentation::convex_hull::ConvexHullPresenter::on_toggle_compute_on_point_added_requested() {
    compute_on_point_added_ = !compute_on_point_added_;
    view_.display_compute_on_point_added_state(compute_on_point_added_);
    view_.display_status(std::string{"Dynamic computing "} + (compute_on_point_added_ ? "enabled" : "disabled"));

    if (compute_on_point_added_ && !actual_convex_hull) {
        on_compute_requested();
    }
}
