#pragma once
#include <QtCore/QRegularExpression>

// An OpenGL context can be implemented entirely on the CPU. Reject software
// and virtual devices first, then require a recognizable physical GPU family.
// New or opaque renderer strings stay unverified until checked on hardware.
static bool recognizedGpu(const QString& name) {
    static const QRegularExpression excluded(
        "llvmpipe|softpipe|swrast|swiftshader|lavapipe|software|virtual|virgl|virtio|"
        "vmware|svga|parallels|gdi generic|basic render|unknown|zink|d3d12|angle",
        QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression family(
        "Apple M[0-9]|GeForce|Quadro|NVIDIA (RTX|T[0-9])|Radeon|Intel.*(Graphics|Arc|Iris|UHD)|"
        "Adreno|Mali-|V3D [0-9]",
        QRegularExpression::CaseInsensitiveOption);
    return !excluded.match(name).hasMatch() && family.match(name).hasMatch();
}

static void checkGraphics(QQuickWindow& win,const Canvas& canvas) {
    const auto api=win.rendererInterface()->graphicsApi();
    if(qEnvironmentVariableIsSet("BQT_REQUIRE_METAL"))
        require(api==QSGRendererInterface::Metal,"Metal scene graph required");
    QString device;
#ifdef BQT_RENDER_CONTROL_TEST
    device=static_cast<RenderTestWindow&>(win).deviceName();
    const auto stats=canvas.stats();
    require(stats.native && stats.vertexBytes>0 && stats.labels>0 && !stats.bytes,
            "native scene graph geometry and text, no raster tiles");
#else
    require(api==QSGRendererInterface::Software && !canvas.stats().native,"Qt software backend required");
#endif
    const bool hardware=recognizedGpu(device);
    qInfo("BQT_RENDER platform=%s backend=%s Qt=%s device=\"%s\" hardware=%s",
          qPrintable(QGuiApplication::platformName()),backendName(api),qVersion(),
          qPrintable(device),hardware ? "recognized" : "unverified");
    if(qEnvironmentVariableIsSet("BQT_REQUIRE_HARDWARE"))
        require(hardware,"physical GPU required, software, virtual or unidentified renderer refused");
}
