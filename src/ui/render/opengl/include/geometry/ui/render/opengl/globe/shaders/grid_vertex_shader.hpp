#pragma once

namespace geometry::ui::render::opengl::globe::shaders {
    // language=GLSL
    constexpr char grid_vertex_shader[] = R"glsl(
#version 150 core

in vec3 a_vertex_position;

uniform mat4 u_model_view_projection;

void main() {
    gl_Position = u_model_view_projection * vec4(a_vertex_position, 1.0);
}
)glsl";
}
