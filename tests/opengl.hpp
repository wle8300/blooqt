#pragma once
#include <QtGui/QOffscreenSurface>
#include <QtGui/QOpenGLContext>
#include <QtGui/QOpenGLFunctions>
#include <QtOpenGL/QOpenGLFramebufferObject>
#include <QtQuick/QQuickGraphicsDevice>
#include <QtQuick/QQuickRenderControl>
#include <QtQuick/QQuickRenderTarget>

// Use the selected QPA plugin's real GL context, but never show a window or
// invoke the compositor. Read back the texture that Qt Quick actually draws.
class OpenGLTestWindow final : public QQuickWindow {
    QQuickRenderControl& driver;
    QOpenGLContext context;
    QOffscreenSurface surface;
    std::unique_ptr<QOpenGLFramebufferObject> framebuffer;
    bool submitted=false;

    void makeCurrent() {
        if(!surface.isValid() || !context.makeCurrent(&surface))
            qFatal("Cannot activate the offscreen OpenGL context");
    }

public:
    explicit OpenGLTestWindow(QQuickRenderControl& control)
        : QQuickWindow(&control), driver(control) {
        // Qt Quick creates its own fallback surface from requestedFormat().
        // The imported EGL context must use the same config on Wayland.
        context.setFormat(requestedFormat());
        if(!context.create()) qFatal("Cannot create the platform OpenGL context");
        surface.setFormat(context.format());
        surface.create();
        makeCurrent();
        setGraphicsDevice(QQuickGraphicsDevice::fromOpenGLContext(&context));
        if(!driver.initialize() || rendererInterface()->graphicsApi()!=QSGRendererInterface::OpenGL)
            qFatal("Qt Quick did not initialize the OpenGL backend");
        connect(this,&QQuickWindow::beforeRenderPassRecording,this,[this] {
            submitted=QOpenGLContext::currentContext()==&context &&
                rendererInterface()->getResource(this,QSGRendererInterface::OpenGLContextResource)==&context;
        },Qt::DirectConnection);
    }

    ~OpenGLTestWindow() override {
        makeCurrent();
        setRenderTarget({});
        driver.invalidate();
        framebuffer.reset();
        context.doneCurrent();
    }

    void fit(QSize size) {
        resize(size);
        contentItem()->setSize(size);
        makeCurrent();
        const auto pixels=size*effectiveDevicePixelRatio();
        auto next=std::make_unique<QOpenGLFramebufferObject>(pixels);
        if(!next->isValid() || !next->texture()) qFatal("Cannot allocate OpenGL render texture");
        auto target=QQuickRenderTarget::fromOpenGLTexture(next->texture(),pixels);
        target.setDevicePixelRatio(effectiveDevicePixelRatio());
        setRenderTarget(target);
        framebuffer=std::move(next);
    }

    QImage capture() {
        if(isVisible() || handle()) qFatal("OpenGL test window must remain offscreen");
        driver.polishItems();
        makeCurrent();
        submitted=false;
        driver.beginFrame();
        driver.sync();
        driver.render();
        driver.endFrame();
        if(!submitted) qFatal("Scene graph did not record into the selected OpenGL context");
        makeCurrent();
        auto image=framebuffer->toImage();
        if(image.isNull() || context.functions()->glGetError()!=GL_NO_ERROR)
            qFatal("OpenGL frame readback failed");
        return image;
    }

    QString deviceName() {
        makeCurrent();
        const auto *renderer=context.functions()->glGetString(GL_RENDERER);
        return renderer ? QString::fromLatin1(reinterpret_cast<const char*>(renderer)) : QString();
    }
};
