#include <geometry/ui/render/opengl/globe/globe_renderer.hpp>

#include <QOpenGLVersionFunctionsFactory>

#include <geometry/ui/render/backend/globe/camera_matrices.hpp>

namespace {
    void debug_log(const QOpenGLContext* context, QOpenGLFunctions_3_2_Core* functions_) {
        const QSurfaceFormat format = context->format();

        qInfo() << "OpenGL version:" << format.majorVersion() << format.minorVersion();

        const auto get_gl_string = [functions_](const GLenum name) {
            const GLubyte* value = functions_->glGetString(name);
            if (value == nullptr) {
                return QStringLiteral("<unavailable>");
            }

            return QString::fromLatin1(value);
        };

        qInfo().noquote() << "OpenGL vendor:" << get_gl_string(GL_VENDOR);
        qInfo().noquote() << "OpenGL renderer:" << get_gl_string(GL_RENDERER);
        qInfo().noquote() << "GLSL version:" << get_gl_string(GL_SHADING_LANGUAGE_VERSION);
    }
}

bool geometry::ui::render::opengl::globe::GlobeRendererGL::initialize() {
    auto* context = QOpenGLContext::currentContext();
    if (!context) {
        qCritical() << "No active OpenGL context during globe renderer initialization.";
        return false;
    }

    if (initialized) {
        release();
    }

    functions_ = QOpenGLVersionFunctionsFactory::get<QOpenGLFunctions_3_2_Core>(context);
    if (!functions_) {
        qCritical() << "OpenGL 3.2 Core functions unavailable.";
        return false;
    }

    debug_log(context, functions_); // FIXME remove before release

    try {
        if (!surface_pass_.initialize() || !grid_pass_.initialize()) {
            release();
            return false;
        }
    } catch (const std::exception& error) {
        qCritical() << "Globe renderer initialization failed:" << error.what();
        release();
        return false;
    }

    return initialized = true;
}

void geometry::ui::render::opengl::globe::GlobeRendererGL::render(const FrameState& frame_state, const float aspect_ratio) {
    if (!initialized || !functions_) {
        return;
    }

    functions_->glEnable(GL_DEPTH_TEST);
    functions_->glDepthFunc(GL_LESS);
    functions_->glEnable(GL_CULL_FACE);
    functions_->glCullFace(GL_BACK);
    functions_->glFrontFace(GL_CCW);
    functions_->glClearColor(0.025, 0.035, 0.065, 1);
    functions_->glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    const auto matrices = backend::globe::compute_globe_matrices(
        projection_config,
        frame_state.camera,
        {
            .fov = frame_state.fov,
            .aspect_ratio = aspect_ratio
        }
    );

    surface_pass_.update_geometry({
        .sphere = frame_state.sphere,
        .detail = frame_state.globe_detail.sphere
    });
    surface_pass_.draw(*functions_, matrices);

    if (frame_state.show_grid) {
        grid_pass_.update_geometry({
            .sphere = frame_state.sphere,
            .detail = frame_state.globe_detail.grid
        });
        grid_pass_.draw(*functions_, matrices);
    }
}

void geometry::ui::render::opengl::globe::GlobeRendererGL::release() noexcept {
    surface_pass_.release();
    grid_pass_.release();

    initialized = false;
    functions_ = nullptr;
}
