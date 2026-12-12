#pragma once

#include <QCheckBox>
#include <QPushButton>
#include <QSpinBox>

#include <geometry/ui/utils/named_widget.hpp>

namespace geometry::ui::globe {
    inline constexpr NamedWidget<QPushButton> play_button_descriptor{"play_button"};
    inline constexpr NamedWidget<QPushButton> pause_button_descriptor{"pause_button"};
    inline constexpr NamedWidget<QPushButton> play_pause_button_descriptor{"play_pause_button"};
    inline constexpr NamedWidget<QCheckBox> show_grid_checkbox_descriptor{"show_grid_checkbox"};
    inline constexpr NamedWidget<QSpinBox> sphere_parallels_spin_box_descriptor{"sphere_parallels_spin_box"};
    inline constexpr NamedWidget<QSpinBox> sphere_meridians_spin_box_descriptor{"sphere_meridians_spin_box"};
    inline constexpr NamedWidget<QSpinBox> grid_parallels_spin_box_descriptor{"grid_parallels_spin_box"};
    inline constexpr NamedWidget<QSpinBox> grid_meridians_spin_box_descriptor{"grid_meridians_spin_box"};
}
