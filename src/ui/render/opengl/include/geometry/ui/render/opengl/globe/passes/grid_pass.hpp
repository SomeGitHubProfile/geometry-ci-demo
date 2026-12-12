#pragma once

#include <QOpenGLBuffer>
#include <QOpenGLFunctions_3_2_Core>
#include <QOpenGLShaderProgram>
#include <QOpenGLVertexArrayObject>

#include <geometry/ui/render/globe/grid_view.hpp>
#include <geometry/ui/render/backend/globe/camera_matrices.hpp>

namespace geometry::ui::render::opengl::globe::passes {
    class GridPass final {
        int vertex_count_{};
        std::optional<Sphere> cached_sphere_{};
        std::optional<GridDetail> cached_detail_{};

        std::unique_ptr<QOpenGLShaderProgram> program_{};
        QOpenGLVertexArrayObject vao_{};
        QOpenGLBuffer vbo_{QOpenGLBuffer::VertexBuffer};

    public:
        [[nodiscard]] bool initialize();
        void update_geometry(backend::globe::GridView grid_view);
        void draw(QOpenGLFunctions_3_2_Core& functions, const backend::globe::TransformMatrices& matrices);
        void release() noexcept;
    };
}
