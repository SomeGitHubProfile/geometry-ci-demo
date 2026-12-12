#pragma once

#include <QOpenGLWidget>

#include <geometry/ui/render/globe/globe_renderer.hpp>

using geometry::ui::render::globe::FrameState;

namespace geometry::ui::render::opengl::globe {
    class GlobeRendererGL;

    class GlobeWidgetGL final : public render::globe::GlobeRenderer, public QOpenGLWidget {
        std::unique_ptr<GlobeRendererGL> renderer_;
        QMetaObject::Connection context_connection_{};
        FrameState frame_state_{};
        float aspect_ratio_{};

    public:
        explicit GlobeWidgetGL(QWidget* parent = nullptr);

        GlobeWidgetGL(const GlobeWidgetGL&) = delete;
        GlobeWidgetGL(GlobeWidgetGL&&) = delete;

        ~GlobeWidgetGL() override;

    private:
        void cleanup();

    protected:
        void initializeGL() override;
        void resizeGL(int width, int height) override;
        void paintGL() override;

    public:
        void set_frame(FrameState) override;
        void request_update() override;
    };
}
