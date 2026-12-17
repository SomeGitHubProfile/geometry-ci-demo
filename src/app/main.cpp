#include <memory>

#include <QApplication>
#include <QLabel>
#include <QString>
#include <Qt>

#include <geometry/ui/configure_render.hpp>

#include <geometry/presentation/orientation_predicate/orientation_predicate_presenter.hpp>
#include <geometry/ui/orientation_predicate_widget/orientation_predicate_canvas.hpp>

#include <geometry/application/convex_hull/compute_convex_hull.hpp>
#include <geometry/presentation/convex_hull/convex_hull_presenter.hpp>
#include <geometry/ui/convex_hull_widget/convex_hull_widget.hpp>

#include <geometry/application/globe/globe_world.hpp>
#include <geometry/presentation/globe/globe_presenter.hpp>
#include <geometry/ui/globe_widget/globe_widget.hpp>

#include <geometry/ui/main_window.hpp>

int main(int argc, char* argv[]) {
    geometry::ui::configure_render();

    QApplication application{argc, argv};
    geometry::ui::MainWindow window{};

    auto* overview = new QLabel{QStringLiteral("Computational Geometry")};
    overview->setAlignment(Qt::AlignCenter);
    window.add_tab(QStringLiteral("Overview"), overview);

    auto* orientation_predicate_widget = new geometry::ui::orientation_predicate::OrientationPredicateCanvas{};
    auto orientation_predicate_presenter = std::make_unique<geometry::presentation::orientation_predicate::OrientationPredicatePresenter>(*orientation_predicate_widget);
    window.add_tab(QStringLiteral("Orientation predicate"), orientation_predicate_widget);

    geometry::application::ComputeConvexHull compute_convex_hull{};
    auto* convex_hull_widget = new geometry::ui::convex_hull::ConvexHullWidget{};
    auto convex_hull_presenter = std::make_unique<geometry::presentation::convex_hull::ConvexHullPresenter>(*convex_hull_widget, compute_convex_hull);
    window.add_tab(QStringLiteral("Convex Hull"), convex_hull_widget);

    geometry::application::globe::GlobeWorld globe_world{};
    auto* globe_widget = new geometry::ui::globe::GlobeWidget{};
    auto globe_presenter = std::make_unique<geometry::presentation::globe::GlobePresenter>(*globe_widget, globe_world);
    window.add_tab(QStringLiteral("Globe"), globe_widget);

    window.showMaximized();
    return QApplication::exec();
}
