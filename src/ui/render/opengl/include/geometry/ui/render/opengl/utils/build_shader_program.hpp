#pragma once

#include <memory>
#include <QOpenGLShaderProgram>

namespace geometry::ui::render::opengl::utils {
    enum class AttributeLocation {
        Position,
        Normal
    };

    struct Attribute {
        const char* name;
        AttributeLocation location;
    };

    [[nodiscard]] std::unique_ptr<QOpenGLShaderProgram> build_shader_program(
        const char* vertex_source,
        const char* fragment_source,
        std::initializer_list<Attribute> attributes,
        std::string_view program_name = ""
    );
}
