#include <geometry/ui/render/opengl/globe/passes/surface_pass.hpp>

#include <geometry/ui/render/opengl/utils/build_shader_program.hpp>
#include <geometry/ui/render/opengl/utils/check_size.hpp>
#include <geometry/ui/render/opengl/globe/shaders/surface_vertex_shader.hpp>
#include <geometry/ui/render/opengl/globe/shaders/surface_fragment_shader.hpp>
#include <geometry/ui/render/backend/globe/sphere_mesh.hpp>

using geometry::ui::render::opengl::globe::passes::SurfacePass;
using namespace geometry::ui::render::opengl::utils;
using geometry::ui::render::backend::globe::SphereVertex;

bool SurfacePass::initialize() {
    program_ = build_shader_program(
        shaders::surface_vertex_shader,
        shaders::surface_fragment_shader,
        {
            {
                .name = "a_vertex_position",
                .location = AttributeLocation::Position
            },
            {
                .name = "a_vertex_normal",
                .location = AttributeLocation::Normal
            }
        }
    );
    if (!program_) {
        return false;
    }

    if (!vao_.create() || !vbo_.create() || !ibo_.create()) {
        return false;
    }

    vao_.bind();
    if (!vbo_.bind() || !ibo_.bind()) {
        vao_.release();
        return false;
    }

    program_->bind();
    constexpr auto position_location = static_cast<int>(AttributeLocation::Position);
    program_->enableAttributeArray(position_location);
    program_->setAttributeBuffer(
        position_location,
        GL_FLOAT,
        offsetof(SphereVertex, position),
        3,
        sizeof(SphereVertex)
    );

    constexpr auto normal_location = static_cast<int>(AttributeLocation::Normal);
    program_->enableAttributeArray(normal_location);
    program_->setAttributeBuffer(
        normal_location,
        GL_FLOAT,
        offsetof(SphereVertex, normal),
        3,
        sizeof(SphereVertex)
    );

    program_->release();
    vao_.release();
    vbo_.release();
    ibo_.release();
    return true;
}

void SurfacePass::update_geometry(const backend::globe::SphereView sphere_view) {
    if (sphere_view.sphere == cached_sphere_ && sphere_view.detail == cached_detail_) {
        return;
    }

    const auto [vertices, indices] = backend::globe::build_sphere(sphere_view);

    vbo_.bind();
    vbo_.allocate(
        vertices.data(),
        checked_buffer_size(
            vertices.size(),
            sizeof(SphereVertex)
        )
    );
    vbo_.release();

    ibo_.bind();
    ibo_.allocate(
        indices.data(),
        checked_buffer_size(
            indices.size(),
            sizeof(std::uint32_t)
        )
    );

    index_count_ = checked_draw_count(indices.size());
    cached_sphere_ = sphere_view.sphere;
    cached_detail_ = sphere_view.detail;
}

void SurfacePass::draw(QOpenGLFunctions_3_2_Core& functions, const backend::globe::TransformMatrices& matrices) {
    if (index_count_ <= 0 || !program_->bind()) {
        return;
    }

    program_->setUniformValue("u_model_view_projection", QMatrix4x4{matrices.view_projection.data()});
    program_->setUniformValue("u_normal_matrix", QMatrix3x3{matrices.normal_matrix.data()});

    vao_.bind();
    functions.glDrawElements(GL_TRIANGLES, index_count_, GL_UNSIGNED_INT, nullptr);
    vao_.release();
    program_->release();
}

void SurfacePass::release() noexcept {
    if (vao_.isCreated()) {
        vao_.destroy();
    }

    if (vbo_.isCreated()) {
        vbo_.destroy();
    }

    if (ibo_.isCreated()) {
        ibo_.destroy();
    }

    program_.reset();
    index_count_ = 0;
    cached_sphere_.reset();
    cached_detail_.reset();
}
