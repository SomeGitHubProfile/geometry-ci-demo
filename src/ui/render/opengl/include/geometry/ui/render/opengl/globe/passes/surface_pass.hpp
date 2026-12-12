#pragma once

#include <QOpenGLBuffer>
#include <QOpenGLFunctions_3_2_Core>
#include <QOpenGLShaderProgram>
#include <QOpenGLVertexArrayObject>

#include <geometry/ui/render/globe/sphere_view.hpp>
#include <geometry/ui/render/backend/globe/camera_matrices.hpp>

namespace geometry::ui::render::opengl::globe::passes {
    class SurfacePass final {
        int index_count_{};
        std::optional<Sphere> cached_sphere_{};
        std::optional<SphereDetail> cached_detail_{};

        std::unique_ptr<QOpenGLShaderProgram> program_{};
        QOpenGLVertexArrayObject vao_{};
        QOpenGLBuffer vbo_{QOpenGLBuffer::VertexBuffer};
        QOpenGLBuffer ibo_{QOpenGLBuffer::IndexBuffer};

    public:
        [[nodiscard]] bool initialize();
        void update_geometry(backend::globe::SphereView sphere_view);
        void draw(QOpenGLFunctions_3_2_Core& functions, const backend::globe::TransformMatrices& matrices);
        void release() noexcept;
    };
}
