#pragma once

#include <QMainWindow>

class QTabWidget;

namespace geometry::ui {
    class MainWindow final : public QMainWindow {
        QTabWidget* tabs;

    public:
        explicit MainWindow(QWidget* parent = nullptr);
        int add_tab(const QString& title, QWidget* page);
    };
}
