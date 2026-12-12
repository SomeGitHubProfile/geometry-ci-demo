#include <geometry/ui/render/opengl/globe/passes/grid_pass.hpp>

#include <geometry/ui/render/opengl/utils/build_shader_program.hpp>
#include <geometry/ui/render/opengl/utils/check_size.hpp>
#include <geometry/ui/render/opengl/globe/shaders/grid_vertex_shader.hpp>
#include <geometry/ui/render/opengl/globe/shaders/grid_fragment_shader.hpp>
#include <geometry/ui/render/backend/globe/sphere_mesh.hpp>

using geometry::ui::render::opengl::globe::passes::GridPass;
using namespace geometry::ui::render::opengl::utils;

bool GridPass::initialize() {
    program_ = build_shader_program(
        shaders::grid_vertex_shader,
        shaders::grid_fragment_shader,
        {{
            .name = "a_vertex_position",
            .location = AttributeLocation::Position
        }}
    );
    if (!program_) {
        return false;
    }

    if (!vao_.create() || !vbo_.create()) {
        return false;
    }

    vao_.bind();
    if (!vbo_.bind()) {
        vao_.release();
        return false;
    }

    program_->bind();
    constexpr auto position_location = static_cast<int>(AttributeLocation::Position);
    program_->enableAttributeArray(position_location);
    program_->setAttributeBuffer(
        position_location,
        GL_FLOAT,
        0,
        3,
        sizeof(Vec3f)
    );

    program_->release();
    vao_.release();
    vbo_.release();
    return true;
}

void GridPass::update_geometry(const backend::globe::GridView grid_view) {
    if (grid_view.sphere == cached_sphere_ && grid_view.detail == cached_detail_) {
        return;
    }

    const auto [vertices] = backend::globe::build_grid(grid_view);

    vbo_.bind();
    vbo_.allocate(
        vertices.data(),
        checked_buffer_size(
            vertices.size(),
            sizeof(Vec3f)
        )
    );
    vbo_.release();

    vertex_count_ = checked_draw_count(vertices.size());
    cached_sphere_ = grid_view.sphere;
    cached_detail_ = grid_view.detail;
}

void GridPass::draw(QOpenGLFunctions_3_2_Core& functions, const backend::globe::TransformMatrices& matrices) {
    if (vertex_count_ <= 0 || !program_->bind()) {
        return;
    }

    program_->setUniformValue("u_model_view_projection", QMatrix4x4{matrices.view_projection.data()});
    program_->setUniformValue("u_color", QVector4D{0.55, 0.82, 0.95, 1});

    vao_.bind();
    functions.glDrawArrays(GL_LINES, 0, vertex_count_);
    vao_.release();
    program_->release();
}

void GridPass::release() noexcept {
    if (vao_.isCreated()) {
        vao_.destroy();
    }

    if (vbo_.isCreated()) {
        vbo_.destroy();
    }

    program_.reset();
    vertex_count_ = 0;
    cached_sphere_.reset();
    cached_detail_.reset();
}
