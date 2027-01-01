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
#include "trial.hpp"

// No AppKit activation, native display surface, show(), or global input events.
// The offscreen platform is mandatory even on the Metal path.
struct Target final : Surface {
    QQuickRenderControl control;
    QQuickWindow win{&control};
    id<MTLDevice> device=nil;
    id<MTLCommandQueue> queue=nil;
    id<MTLTexture> texture=nil;
    id<MTLCommandBuffer> submitted=nil;
    QImage pixels;
    const bool metal;
    const QString directory;
    const int baseline;
    std::vector<QImage> reference;
    qint64 changed=0;
    int peak=0, verified=0;
    Target(bool gpu,QString path,int base):metal(gpu),directory(path),baseline(base) {
        const QSize size(1000,620);
        win.resize(size);
        win.contentItem()->setSize(size);
        pixels=QImage(size,QImage::Format_ARGB32_Premultiplied);
        if(metal) {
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
        } else {
            win.setRenderTarget(QQuickRenderTarget::fromPaintDevice(&pixels));
        }
    }
    ~Target() {
        win.setRenderTarget({});
        control.invalidate();
    }
    const QImage& frame() override {
        if(win.isVisible() || win.handle()) reject("A native window is not permitted");
        control.polishItems();
        submitted=nil; gpuUS=0;
        if(metal) control.beginFrame();
        control.sync();
        control.render();
        if(metal) {
            // Qt completes offscreen work in endFrame. Keep the texture and
            // the actual Qt command buffer alive through the readback.
            control.endFrame();
            if(submitted) {
                [submitted waitUntilCompleted];
                if(submitted.status!=MTLCommandBufferStatusCompleted) reject("Metal command failed");
                if(submitted.GPUStartTime>0 && submitted.GPUEndTime>=submitted.GPUStartTime)
                    gpuUS=(submitted.GPUEndTime-submitted.GPUStartTime)*1.e6;
            }
            [texture getBytes:pixels.bits() bytesPerRow:pixels.bytesPerLine()
                fromRegion:MTLRegionMake2D(0,0,pixels.width(),pixels.height()) mipmapLevel:0];
        }
        return pixels;
    }
    void verify(const QImage& img,int phase,int index) override {
        if(phase==baseline) {
            reference.push_back(img.copy());
            return;
        }
        if(size_t(index)>=reference.size()) reject("Missing reference image");
        const QImage& ref=reference[index];
        int maxDelta=0;
        qint64 diff=0;
        for(int y=0;y<img.height();++y) {
            const uchar *a=ref.constScanLine(y), *b=img.constScanLine(y);
            for(int x=0;x<img.width()*4;x+=4) {
                if(std::memcmp(a+x,b+x,4)==0) continue;
                ++diff;
                for(int c=x;c<x+4;++c) maxDelta=std::max(maxDelta,std::abs(int(a[c])-int(b[c])));
            }
        }
        peak=std::max(peak,maxDelta);
        changed+=diff;
        ++verified;
        // The historical renderer change rounded some channels differently.
        // The current pointer path should match Phase 8 exactly.
        if(maxDelta>(baseline==7 ? 2 : 0)) {
            ref.save(directory+"/reference.png");
            img.save(directory+"/difference.png");
            reject("Visual mismatch in frame %d, %lld pixels, peak channel change %d",index,diff,maxDelta);
        }
    }
};

using File=std::unique_ptr<FILE,decltype(&std::fclose)>;
static File append(const QString& path) {
    File stream(std::fopen(path.toUtf8().constData(),"a"),std::fclose);
    if(!stream) reject("Cannot append %s",qPrintable(path));
    return stream;
}

int main(int argc,char** argv) {
    @autoreleasepool {
        if(argc!=6) return 2;
        const QString root=QString::fromLocal8Bit(argv[1]);
        const QString dir=QString::fromLocal8Bit(argv[2]);
        const QByteArray mode=argv[3];
        const bool current=mode=="verify-current" || mode=="verify-current-metal";
        const bool software=mode=="check" || mode=="verify-current";
        const bool timed=mode=="animated";
        const int baseline=current ? 8 : 7;
        if(!current && !timed && !software) return 2;
        const int runs=timed ? std::atoi(argv[4]) : 0, samples=std::atoi(argv[5]);
        if((timed && (runs<2 || runs%2)) ||
            samples<2 || samples%2) return 2;
        qputenv("QT_QPA_PLATFORM","offscreen");
        if(software) qputenv("QT_QUICK_BACKEND","software");
        else qputenv("QT_QUICK_BACKEND","rhi");
        QCoreApplication::setAttribute(Qt::AA_PluginApplication);
        QGuiApplication app(argc,argv);
        if(app.platformName()!="offscreen") reject("Offscreen platform required");
        QQuickWindow::setGraphicsApi(software ? QSGRendererInterface::Software : QSGRendererInterface::Metal);
        std::array<QLibrary,2> modules;
        decltype(&bqt_trial) trial[2]{};
        for(int i=0;i<2;++i) {
            const int v=baseline+i;
            auto& module=modules[i];
            module.setFileName(root+QString("/v%1/cabin.dylib").arg(v));
            module.setLoadHints(QLibrary::PreventUnloadHint);
            trial[i]=reinterpret_cast<decltype(&bqt_trial)>(module.resolve("bqt_trial"));
            if(!trial[i]) reject("%s unavailable: %s",sourceName(v),qPrintable(module.errorString()));
        }
        qputenv("BQT_AUDIT_PATH",dir.toUtf8());
        auto log=append(dir+"/system.txt"), rows=append(dir+"/raw.csv");
        std::fprintf(log.get(),"%s vs %s, %s.\n",sourceName(baseline),sourceName(baseline+1),
                     software ? "software" : "Metal");
        Target target(!software,dir,baseline);
        // Pair zero audits two whole gestures per control. Calibration,
        // captures and pixel checks are entirely outside the measured trials.
        for(int run=0;run<=runs;++run) {
            const int n=run ? samples : 2;
            const int frames=34*n+(run ? 0 : 12+int(std::size(auditSteps)));
            QByteArray digest[2];
            for(int i=0;i<2;++i) {
                const int slot=(run==0 || run%2) ? i : 1-i;
                if(trial[slot](target.win,target,run,n,run ? rows.get() : nullptr,log.get(),digest[slot])!=0 ||
                    digest[slot].size()!=frames*64) reject("%s trial failed",sourceName(baseline+slot));
                QCoreApplication::sendPostedEvents(nullptr,QEvent::DeferredDelete);
                target.frame();
            }
            if(digest[0]!=digest[1]) reject("%s and %s display lists diverged",
                                           sourceName(baseline),sourceName(baseline+1));
            if(run==0) {
                if(target.verified!=frames || target.reference[0]==target.reference[5]) reject("Missing animation frames");
                target.reference.clear();
                std::fprintf(log.get(),"Audit across %d frames, %lld changed pixels, largest channel delta %d/255.\n",
                             target.verified,target.changed,target.peak);
            }
            std::fprintf(log.get(),"Pair %d matched %d Blood frames.\n",run,frames);
            std::fflush(log.get());
            std::fprintf(stderr,"Offscreen %s %s %d/%d passed (%d matched frames)\n",
                         software ? "software" : "Metal",run ? "pair" : "audit",run,runs,frames);
        }
        if(timed && qEnvironmentVariableIsSet("BQT_CAPTURE_DIR")) {
            QByteArray unused;
            if(trial[1](target.win,target,-1,0,nullptr,log.get(),unused)) return 2;
        }
        if(std::fflush(rows.get()) || std::ferror(rows.get())) return 2;
        return 0;
    }
}
