#include <catch2/catch_session.hpp>

#include <QApplication>

int main(int argc, char* argv[]) {
    int qt_argc = 1;
    char* qt_argv[] = { argv[0], nullptr };
    QApplication application{qt_argc, qt_argv};
    return Catch::Session().run(argc, argv);
}
