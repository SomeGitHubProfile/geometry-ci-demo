#pragma once

namespace geometry::ui::render::opengl::globe::shaders {
    // language=GLSL
    constexpr char surface_fragment_shader[] = R"glsl(
#version 150 core

in vec3 v_normal;

out vec4 fragment_color;

void main() {
    vec3 normal = normalize(v_normal);
    vec3 light_direction = normalize(vec3(-0.4, -0.6, 0.7));

    float diffuse = max(dot(normal, light_direction), 0.0);
    vec3 base_color = vec3(0.08, 0.25, 0.48);
    vec3 color = base_color * (0.25 + 0.75 * diffuse);

    fragment_color = vec4(color, 1.0);
}
)glsl";
}
