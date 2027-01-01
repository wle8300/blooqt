#pragma once
#import <Metal/Metal.h>
#include <QtQuick/QQuickGraphicsDevice>
#include <QtQuick/QQuickRenderControl>
#include <QtQuick/QQuickRenderTarget>

// One private scene, with no platform window or global keyboard/mouse events.
// The same interaction tests run on this texture and Qt's software platform.
class MetalTestWindow final : public QQuickWindow {
    QQuickRenderControl& driver;
    id<MTLDevice> device=MTLCreateSystemDefaultDevice();
    id<MTLCommandQueue> queue=[device newCommandQueue];
    id<MTLTexture> texture=nil;
    id<MTLCommandBuffer> submitted=nil;
public:
    explicit MetalTestWindow(QQuickRenderControl& control)
        : QQuickWindow(&control),driver(control) {
        if(!device || !queue) {
            qCritical("Metal device unavailable for offscreen testing.");
            std::exit(2);
        }
        setGraphicsDevice(QQuickGraphicsDevice::fromDeviceAndCommandQueue(
            (MTLDevice*)device,(MTLCommandQueue*)queue));
        if(!driver.initialize() || rendererInterface()->graphicsApi()!=QSGRendererInterface::Metal)
            std::exit(2);
        connect(this,&QQuickWindow::beforeRenderPassRecording,this,[this] {
            submitted=(__bridge id<MTLCommandBuffer>)rendererInterface()->getResource(
                this,QSGRendererInterface::CommandListResource);
        },Qt::DirectConnection);
    }

    ~MetalTestWindow() override {
        setRenderTarget({});
        driver.invalidate();
    }

    QString deviceName() const { return QString::fromNSString(device.name); }

    void fit(QSize size) {
        resize(size);
        contentItem()->setSize(size);
        const auto pixels=size*effectiveDevicePixelRatio();
        auto desc=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatBGRA8Unorm
            width:pixels.width() height:pixels.height() mipmapped:NO];
        desc.usage=MTLTextureUsageRenderTarget | MTLTextureUsageShaderRead;
        desc.storageMode=MTLStorageModeShared;
        texture=[device newTextureWithDescriptor:desc];
        if(!texture) std::exit(2);
        auto target=QQuickRenderTarget::fromMetalTexture((MTLTexture*)texture,pixels);
        target.setDevicePixelRatio(effectiveDevicePixelRatio());
        setRenderTarget(target);
    }

    QImage capture() {
        if(isVisible() || handle()) {
            qCritical("Offscreen Metal tests cannot use a platform window.");
            std::exit(2);
        }
        driver.polishItems();
        submitted=nil;
        driver.beginFrame();
        driver.sync();
        driver.render();
        driver.endFrame();
        if(!submitted) return {};
        [submitted waitUntilCompleted];
        if(submitted.status!=MTLCommandBufferStatusCompleted) return {};
        QImage image(int(texture.width),int(texture.height),QImage::Format_ARGB32_Premultiplied);
        [texture getBytes:image.bits() bytesPerRow:image.bytesPerLine()
            fromRegion:MTLRegionMake2D(0,0,texture.width,texture.height) mipmapLevel:0];
        return image;
    }
};
