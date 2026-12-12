#include <geometry/ui/render/opengl/globe/globe_widget.hpp>

#include <QDebug>

#include <geometry/ui/render/opengl/globe/globe_renderer.hpp>

using namespace geometry::ui::render::opengl::globe;
using geometry::ui::render::UQWRenderPtr;
using geometry::ui::render::QWRenderWeakPtr;

[[nodiscard]] UQWRenderPtr<GlobeRenderer> geometry::ui::render::globe::create_globe_renderer() {
    return std::make_unique<QWRenderWeakPtr<GlobeRenderer>>(new GlobeWidgetGL);
}

GlobeWidgetGL::GlobeWidgetGL(QWidget* parent)
    : QOpenGLWidget{parent}
    , renderer_{std::make_unique<GlobeRendererGL>()}
{
    setMinimumSize(480, 360);
}

GlobeWidgetGL::~GlobeWidgetGL() {
    cleanup();
}

void GlobeWidgetGL::cleanup() {
    disconnect(context_connection_);
    context_connection_ = {};

    if (!renderer_ || context() == nullptr) {
        return;
    }

    makeCurrent();
    renderer_->release();
    doneCurrent();
}

void GlobeWidgetGL::initializeGL() {
    context_connection_ = connect(
        context(),
        &QOpenGLContext::aboutToBeDestroyed,
        this,
        &GlobeWidgetGL::cleanup,
        Qt::DirectConnection
    );

    if (!renderer_->initialize()) {
        qCritical() << "GlobeRenderer initialization failed";
    }
}

void GlobeWidgetGL::resizeGL(const int width, const int height) {
    aspect_ratio_ = static_cast<float>(width) / static_cast<float>(std::max(height, 1));
}

void GlobeWidgetGL::paintGL() {
    renderer_->render(frame_state_, aspect_ratio_);
}

void GlobeWidgetGL::set_frame(const FrameState state) {
    if (frame_state_ == state) {
        return;
    }
    frame_state_ = state;
}

void GlobeWidgetGL::request_update() {
    update();
}
