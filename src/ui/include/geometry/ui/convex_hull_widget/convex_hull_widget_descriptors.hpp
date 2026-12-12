#pragma once

#include <QCheckBox>
#include <QPushButton>
#include <QLabel>

#include <geometry/ui/utils/named_widget.hpp>

namespace geometry::ui::convex_hull {
    inline constexpr NamedWidget<QWidget> canvas_descriptor{"canvas"};
    inline constexpr NamedWidget<QPushButton> compute_button_descriptor{"compute_button"};
    inline constexpr NamedWidget<QPushButton> clear_button_descriptor{"clear_button"};
    inline constexpr NamedWidget<QCheckBox> compute_on_point_added_checkbox_descriptor{"compute_on_point_added_checkbox"};
    inline constexpr NamedWidget<QLabel> status_label_descriptor{"status_label"};
}
