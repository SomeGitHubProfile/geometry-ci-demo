#pragma once

namespace geometry::ui::render::opengl::globe::shaders {
    // language=GLSL
    constexpr char surface_vertex_shader[] = R"glsl(
#version 150 core

in vec3 a_vertex_position;
in vec3 a_vertex_normal;

uniform mat4 u_model_view_projection;
uniform mat3 u_normal_matrix;

out vec3 v_normal;

void main() {
    v_normal = normalize(u_normal_matrix * a_vertex_normal);
    gl_Position = u_model_view_projection * vec4(a_vertex_position, 1.0);
}
)glsl";
}
