#include <catch2/catch_test_macros.hpp>

#include <geometry/ui/convex_hull_widget/convex_hull_widget.hpp>

#include <string>

#include <QTest>
#include <QWidget>

#include <geometry/ui/convex_hull_widget/convex_hull_widget_descriptors.hpp>

using namespace geometry::ui::convex_hull;

TEST_CASE("ConvexHullWidget forwards point clicks") {
    ConvexHullWidget view;
    view.resize(640, 480);

    auto* canvas = findWidget(view, canvas_descriptor);

    REQUIRE(canvas != nullptr);

    int called_count = 0;
    geometry::maths::types::Point2D received_point{};

    view.set_point_add_requested_handler(
        [&](const geometry::maths::types::Point2D<> point) {
            ++called_count;
            received_point = point;
        }
    );

    view.show();
    QApplication::processEvents();

    QTest::mouseClick(
        canvas,
        Qt::LeftButton,
        Qt::NoModifier,
        QPoint{80, 90}
    );

    constexpr geometry::maths::types::Point2D expected_point{80.0, 90.0};

    REQUIRE(called_count == 1);
    REQUIRE(received_point == expected_point);
}

TEST_CASE("ConvexHullWidget forwards button actions") {
    ConvexHullWidget view;
    view.resize(640, 480);

    auto* compute_button = findWidget(view, compute_button_descriptor);
    auto* clear_button = findWidget(view, clear_button_descriptor);

    REQUIRE(compute_button != nullptr);
    REQUIRE(clear_button != nullptr);

    int compute_count = 0;
    int clear_count = 0;

    view.set_compute_requested_handler(
        [&] {
            ++compute_count;
        }
    );

    view.set_clear_requested_handler(
        [&] {
            ++clear_count;
        }
    );

    view.show();
    QApplication::processEvents();

    QTest::mouseClick(compute_button, Qt::LeftButton);
    QTest::mouseClick(clear_button, Qt::LeftButton);

    REQUIRE(compute_count == 1);
    REQUIRE(clear_count == 1);
}

TEST_CASE("ConvexHullWidget updates status text") {
    ConvexHullWidget view;

    auto* status_label = findWidget(view, status_label_descriptor);

    REQUIRE(status_label != nullptr);

    constexpr auto text = "Test status text";
    view.display_status(text);

    REQUIRE(status_label->text() == QString::fromUtf8(text));
}
