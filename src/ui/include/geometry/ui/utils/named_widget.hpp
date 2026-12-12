#pragma once

#include <concepts>

#include <QWidget>

template<std::derived_from<QWidget> T>
struct NamedWidget {
    using type = T;
    std::string_view name;

    explicit constexpr NamedWidget(const std::string_view& name) noexcept : name{name} {}
};

template<std::derived_from<QWidget> T, std::derived_from<T> Widget>
Widget* withName(Widget* widget, NamedWidget<T> descriptor) {
    widget->setObjectName(descriptor.name);
    return widget;
}

template<std::derived_from<QWidget> T>
T* findWidget(const QObject* parent, NamedWidget<T> descriptor) {
    return parent->findChild<T*>(descriptor.name);
}

template<std::derived_from<QWidget> T>
T* findWidget(const QObject& parent, NamedWidget<T> descriptor) {
    return findWidget(&parent, descriptor);
}
