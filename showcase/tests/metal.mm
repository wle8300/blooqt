#if defined(__aarch64__)
#include <arm_acle.h>
#endif
#import <Metal/Metal.h>
#include <QtGui/QGuiApplication>
#include <QtQuick/QQuickWindow>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickRenderControl>
#include <QtQuick/QQuickRenderTarget>
#include <QtQuick/QQuickGraphicsDevice>
#include <QtCore/QLibrary>
#include <QtCore/QDir>
#include <array>
#include <memory>
#define BQT_TEST
#define main bloodqt_production_main
#include "main.cpp"
#undef main

[[noreturn]] static void reject(const char *message) {
    qCritical() << message;
    std::exit(2);
}

// No AppKit activation, native display surface, show(), or global input events.
// The offscreen platform is mandatory even on the Metal path.
struct Target final {
    QQuickRenderControl control;
    QQuickWindow win{&control};
    id<MTLDevice> device=nil;
    id<MTLCommandQueue> queue=nil;
    id<MTLTexture> texture=nil;
    id<MTLCommandBuffer> submitted=nil;
    QImage pixels;


    Target(){
        const QSize size(1120,736);
        win.resize(size);
        win.contentItem()->setSize(size);
        pixels=QImage(size,QImage::Format_ARGB32_Premultiplied);
        {
            device=MTLCreateSystemDefaultDevice();
            queue=[device newCommandQueue];
            if(!device || !queue) reject("No Metal device or command queue");
            win.setGraphicsDevice(QQuickGraphicsDevice::fromDeviceAndCommandQueue(
                (MTLDevice*)device,(MTLCommandQueue*)queue));
            if(!control.initialize() || win.rendererInterface()->graphicsApi()!=QSGRendererInterface::Metal)
                reject("Offscreen Metal initialization failed");
            auto desc=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatBGRA8Unorm
                width:size.width() height:size.height() mipmapped:NO];
            desc.usage=MTLTextureUsageRenderTarget | MTLTextureUsageShaderRead;
            desc.storageMode=MTLStorageModeShared;
            texture=[device newTextureWithDescriptor:desc];
            if(!texture) reject("No Metal render target");
            win.setRenderTarget(QQuickRenderTarget::fromMetalTexture((MTLTexture*)texture,size));
            QObject::connect(&win,&QQuickWindow::beforeRenderPassRecording,&win,[this] {
                auto* api=win.rendererInterface();
                submitted=(__bridge id<MTLCommandBuffer>)api->getResource(&win,QSGRendererInterface::CommandListResource);
            },Qt::DirectConnection);
        }
    }
    ~Target() {
        win.setRenderTarget({});
        control.invalidate();
    }
    const QImage& frame() {
        if(win.isVisible() || win.handle()) reject("A native window is not permitted");
        control.polishItems();
        submitted=nil;
        control.beginFrame();
        control.sync();
        control.render();
        {
            // Qt completes offscreen work in endFrame. Keep the texture and
            // the actual Qt command buffer alive through the readback.
            control.endFrame();
            if(!submitted) reject("No Metal command buffer");
            {
                [submitted waitUntilCompleted];
                if(submitted.status!=MTLCommandBufferStatusCompleted) reject("Metal command failed");
            }
            [texture getBytes:pixels.bits() bytesPerRow:pixels.bytesPerLine()
                fromRegion:MTLRegionMake2D(0,0,pixels.width(),pixels.height()) mipmapLevel:0];
        }
        return pixels;
    }
};

// Exercise the same event handlers and animation timeline as the packaged app.
// Advance the clock explicitly to avoid waiting in real time during rehearsal.
int main(int argc,char **argv) {
    @autoreleasepool {
        qputenv("QT_QPA_PLATFORM","offscreen");
        qputenv("QT_QUICK_BACKEND","rhi");
        QCoreApplication::setAttribute(Qt::AA_PluginApplication);
        QGuiApplication app(argc,argv);
        if(app.platformName()!="offscreen") reject("Offscreen platform required");
        QQuickWindow::setGraphicsApi(QSGRendererInterface::Metal);
        Target target;
        auto& win=target.win;
        auto initial=std::make_unique<Instance>();
        if(!initial->open()) return 2;
        Canvas canvas(win,std::move(initial));
        double now=10000;
        auto render=[&](int delta) {
            now+=delta;
            FrameProbe::time(canvas,now);
            FrameProbe::tick(canvas);
            auto pixels=target.frame().copy();
            require(canvas.stats().native && canvas.stats().bytes==0,"Metal scene graph required");
            return pixels;
        };
        auto click=[&](QPointF p) {
            FrameProbe::time(canvas,++now);
            QMouseEvent down(QEvent::MouseButtonPress,p,win.mapToGlobal(p),Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
            QCoreApplication::sendEvent(&win,&down);
            QMouseEvent up(QEvent::MouseButtonRelease,p,win.mapToGlobal(p),Qt::LeftButton,Qt::NoButton,Qt::NoModifier);
            QCoreApplication::sendEvent(&win,&up);
            FrameProbe::clearHover(canvas);
        };
        QDir output("build/metal");
        if(!output.mkpath("."))return 2;
        require(!checked(ui_start_demo(canvas.handle(),0)) &&
                !checked(ui_start_demo(canvas.handle(),21)),"reject out-of-range demos");
        const auto menu=render(1);
        require(menu.save(output.filePath("menu.png")),"save rendered menu");
        bool good=true;
        for(int i=0;i<20;++i) {
            @autoreleasepool {
                qInfo()<<i+1<<demos[i].name;
                click(tile(i));
                render(1);
                auto before=render(400);
                const auto initialDrawing=FrameProbe::drawing(canvas);
                require(FrameProbe::labels(canvas).contains(demos[i].name),"route to selected app");
                require(before.copy(0,84,1120,644).save(output.filePath(QString("%1.png").arg(i+1,2,10,QChar('0')))),"save rendered screen");
                click(demos[i].tap);
                auto first=render(1);
                auto mid=render(80);
                auto last=render(3200);
                require(last.copy(0,76,1120,660)!=before.copy(0,76,1120,660),"visible control response");
                if(i==0 || i==1 || i==4)
                    require(first!=mid && mid!=last,"animated control changes over time");
                for(auto where:workflows[i]){
                    click(where+QPoint(0,84));
                    render(1);
                    auto next=render(3200);
                    if(next==last){ qWarning()<<"No response at"<<where; good=false; }
                    last=next;
                }
                require(last.copy(0,84,1120,644).save(output.filePath(QString("flow-%1.png").arg(i+1,2,10,QChar('0')))),
                        "save changed workspace");
                click({1043,38});
                render(1);
                auto reset=render(3200);
                if(reset!=before || FrameProbe::drawing(canvas)!=initialDrawing) {
                    int count=0,peak=0; QRect area;
                    for(int y=0;y<736;++y) for(int x=0;x<1120;++x) {
                        auto p=reset.pixel(x,y),q=before.pixel(x,y);
                        if(p==q) continue;
                        count++;
                        area|=QRect(x,y,1,1);
                        for(int ch=0;ch<32;ch+=8)peak=qMax(peak,qAbs(int((p>>ch)&255)-int((q>>ch)&255)));
                    }
                    // Preserve strict command equality. Rebatched translucent edges
                    // may round one channel differently after the scene changes.
                    qInfo()<<"Reset comparison"<<count<<"pixels,"<<peak<<"peak"<<area;
                    if (FrameProbe::drawing(canvas)!=initialDrawing || count>256 || peak>1) good=false;
                }
                click({88,38});
                render(1);
                require(FrameProbe::labels(canvas).contains("BloodQt Showcase"),"return to menu");
                // Exercise the packaged --demo entry point on the same window.
                require(checked(ui_start_demo(canvas.handle(),i+1)),"direct selection");
                render(1);
                render(400);
                require(FrameProbe::drawing(canvas)==initialDrawing,"direct selection matches menu");
                click({88,38});
                render(1);
            }
        }
        require(good,"restore initial Metal image");
        qInfo()<<"20 apps passed on offscreen Metal";
        // Optional continuous, silent walkthrough. Send only rendered app
        // pixels to the encoder. The small contact ring is a presenter aid.
        if(qEnvironmentVariableIsSet("BQT_TOUR")) {
            auto emitFrame=[](const QImage& raw,QPointF tap,int tick,int copies) {
                auto view=raw.copy(0,84,1120,644);
                if(tick>=0 && tick<14) {
                    QPainter p(&view);
                    p.setRenderHint(QPainter::Antialiasing);
                    double radius=10+tick*1.45;
                    p.setOpacity(1-tick/14.0);
                    p.setBrush(QColor(255,255,255,70));
                    p.setPen(QPen(QColor(0,0,0,170),5));
                    p.drawEllipse(tap,radius,radius);
                    p.setPen(QPen(Qt::white,2.5));
                    p.drawEllipse(tap,radius,radius);
                }
                for(int j=0;j<copies;++j)
                    if(fwrite(view.constBits(),1,view.sizeInBytes(),stdout)!=size_t(view.sizeInBytes()))
                        reject("Could not deliver video frame");
            };
            for(int i=0;i<20;++i) {
                @autoreleasepool {
                    click(tile(i));
                    render(1);
                    emitFrame(render(600),{},-1,36);
                    QList<QPoint> points=workflows[i];
                    points.prepend(demos[i].tap-QPoint(0,84));
                    for(auto p:points) {
                        click(p+QPoint(0,84));
                        auto active=render(1);
                        for(int tick=0;tick<30;++tick) {
                            if(tick>0 && checked(ui_animating(canvas.handle()))==1)
                                active=render(tick%3 ? 33 : 34);
                            emitFrame(active,p,tick,1);
                        }
                        emitFrame(render(3200),{},-1,5);
                    }
                    emitFrame(render(30),{},-1,22);
                    click({1043,38});
                    render(3200);
                    click({88,38});
                    render(1);
                }
            }
            fflush(stdout);
        }
    }
    return 0;
}
