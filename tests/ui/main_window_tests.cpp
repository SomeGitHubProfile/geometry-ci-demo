#include <catch2/catch_test_macros.hpp>

#include <geometry/ui/main_window.hpp>

#include <QTabWidget>
#include <QString>
#include <QWidget>

#include <stdexcept>

TEST_CASE("MainWindow adds a tab") {
    geometry::ui::MainWindow window;
    auto* page = new QWidget;

    const int index = window.add_tab(
        QStringLiteral("Overview"),
        page
    );

    const auto* tabs = window.findChild<QTabWidget*>();

    REQUIRE(tabs != nullptr);
    REQUIRE(tabs->count() == 1);
    REQUIRE(tabs->widget(index) == page);
    REQUIRE(tabs->tabText(index) == QStringLiteral("Overview"));
}

TEST_CASE("MainWindow rejects a null page") {
    geometry::ui::MainWindow window;

    REQUIRE_THROWS_AS(
        window.add_tab(QStringLiteral("Invalid"), nullptr),
        std::invalid_argument
    );
}
