#include <geometry/ui/main_window.hpp>

#include <stdexcept>

#include <QTabWidget>

geometry::ui::MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent), tabs(new QTabWidget) {
    setWindowTitle(QStringLiteral("Computational Geometry"));
    resize(1100, 750);
    setCentralWidget(tabs);
}

int geometry::ui::MainWindow::add_tab(const QString& title, QWidget* page) {
    if (page == nullptr) {
        throw std::invalid_argument("Tab page must not be nullptr");
    }
    return tabs->addTab(page, title);
}
