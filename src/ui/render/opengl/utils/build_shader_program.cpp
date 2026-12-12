#include <geometry/ui/render/opengl/utils/build_shader_program.hpp>

std::unique_ptr<QOpenGLShaderProgram> geometry::ui::render::opengl::utils::build_shader_program(
    const char* vertex_source,
    const char* fragment_source,
    std::initializer_list<Attribute> attributes,
    const std::string_view program_name
) {
    auto program = std::make_unique<QOpenGLShaderProgram>();

    const auto log_error = [&](const char* stage) {
        if (program_name.empty()) {
            qCritical().noquote() << stage << "error:" << program->log();
        } else {
            qCritical().noquote() << stage << "error in program" << program_name << ":" << program->log();
        }
    };

    if (!program->addShaderFromSourceCode(QOpenGLShader::Vertex, vertex_source)) {
        log_error("Vertex shader");
        return nullptr;
    }

    if (!program->addShaderFromSourceCode(QOpenGLShader::Fragment, fragment_source)) {
        log_error("Fragment shader");
        return nullptr;
    }

    for (const auto& [name, location] : attributes) {
        program->bindAttributeLocation(name, static_cast<int>(location));
    }

    if (!program->link()) {
        log_error("Shader link");
        return nullptr;
    }

    return program;
}
