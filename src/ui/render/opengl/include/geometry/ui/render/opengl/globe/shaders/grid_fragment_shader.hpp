#pragma once

namespace geometry::ui::render::opengl::globe::shaders {
    // language=GLSL
    constexpr char grid_fragment_shader[] = R"glsl(
#version 150 core

uniform vec4 u_color;

out vec4 fragment_color;

void main() {
    fragment_color = u_color;
}
)glsl";
}
