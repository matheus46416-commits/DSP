#include "OverlayWidget.h"
#include <QApplication>
#include <QImage>
#include <QSurfaceFormat>
#include <QElapsedTimer>
#include <QThread>
#include <cstdio>
static bool render(const QString &path) {
    OverlayWidget widget;
    widget.setModelPath(path);
    widget.setProperty("previewTimeMs", 2400);
    widget.show();
    QElapsedTimer timer;
    timer.start();
    while (!widget.rendererReady() && timer.elapsed() < 5000) {
        QApplication::processEvents();
        QThread::msleep(10);
    }
    if (!widget.rendererReady()) return false;
    const auto frame = widget.grabFramebuffer();
    if (frame.isNull()) return false;
    for (int y = 0; y < frame.height(); ++y)
        for (int x = 0; x < frame.width(); ++x) {
            const auto c = frame.pixelColor(x,y);
            if (c.alpha() > 0 && (c.red() > 30 || c.green() > 30 || c.blue() > 30)) return true;
        }
    return false;
}
int main(int argc, char **argv) {
    QSurfaceFormat format;
    format.setVersion(3,3);
    format.setProfile(QSurfaceFormat::CoreProfile);
    format.setAlphaBufferSize(8);
    format.setDepthBufferSize(24);
    QSurfaceFormat::setDefaultFormat(format);
    QApplication app(argc,argv);
    app.setQuitOnLastWindowClosed(false);
    for (const QString &path : {QStringLiteral("models/SMT2/JackFrost2D/idle.png"), QStringLiteral("model.DAE")}) {
        if (!render(path)) { std::fprintf(stderr,"Rendering failed: %s\n",qPrintable(path)); return 1; }
    }
    return 0;
}
