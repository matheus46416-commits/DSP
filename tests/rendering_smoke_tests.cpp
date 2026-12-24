#include "MaterialRenderPolicy.h"
#include "ItemCatalog.h"
#include <limits>
#include "OverlayWidget.h"
#include "Core.h"
#include "WanderPolicy.h"
#include <algorithm>
#include "HudFrameChecks.h"
#include "WindowsRenderDefaults.h"
#include <QApplication>
#include <QImage>
#include <QSurfaceFormat>
#include <QElapsedTimer>
#include <QRandomGenerator>
#include <QThread>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QMouseEvent>
#include <QScreen>
#include <QLibrary>
#include <QVariant>
#include <cstdio>
#ifdef Q_OS_WIN
#include "WindowsLayeredSurface.h"
#include <cstring>
#endif
static bool cadenceTest(const QString &path) {
    OverlayWidget widget;
    widget.setModelPath(path);
    widget.setProperty("previewTimeMs", 2400);
    widget.setVisualSettings(QJsonObject{{"renderFps", 30}, {"animationOverrides", QJsonObject{
        {"idle", QJsonObject{{"renderFps", 15}}},
        {"attack", QJsonObject{{"renderFps", 60}}}
    }}});
    widget.show();
    if (widget.scheduledRenderIntervalMs() != 67) return false;
    widget.setAnimation("attack", .2);
    if (widget.scheduledRenderIntervalMs() != 17) return false;
    widget.setAnimation("attack", .3);
    if (widget.scheduledRenderIntervalMs() != 17) return false;
    widget.setAnimation("hurt", .1);
    if (widget.scheduledRenderIntervalMs() != 33) return false;
    widget.hide();
    widget.setAnimation("idle", .4);
    widget.show();
    if (widget.scheduledRenderIntervalMs() != 67) return false;
    widget.setVisualSettings({});
    const int fallback = path.endsWith(".png", Qt::CaseInsensitive) ? 33 : 25;
    if (widget.scheduledRenderIntervalMs() != fallback) return false;
    widget.hide();
    return true;
}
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
static QRect alphaBounds(const QImage &frame) {
    QRect result;
    for(int y=0;y<frame.height();++y)for(int x=0;x<frame.width();++x)
        if(frame.pixelColor(x,y).alpha()>48) result|=QRect(x,y,1,1);
    return result;
}
static QRect colorBounds(const QImage &frame,const QColor &color) {
    QRect result;
    for(int y=0;y<frame.height();++y)for(int x=0;x<frame.width();++x)
        if(frame.pixelColor(x,y)==color)result|=QRect(x,y,1,1);
    return result;
}
static bool currentPoseVitals(OverlayWidget &widget, int hp=74, int maxHp=78,
                              int sp=42, int maxSp=45) {
    widget.clearVitals();
    QApplication::processEvents();
    const auto body=alphaBounds(widget.grabFramebuffer());
    widget.setVitals(hp,maxHp,sp,maxSp);
    QApplication::processEvents();
    const auto frame=widget.grabFramebuffer();
    const auto panel=widget.vitalsPanelBounds();
    const qreal dpr=widget.devicePixelRatioF();
    const QRect pixelPanel=QRectF(panel.x()*dpr,panel.y()*dpr,
        panel.width()*dpr,panel.height()*dpr).toAlignedRect();
    const auto h=colorBounds(frame,QColor("#51f777"));
    const auto m=colorBounds(frame,QColor("#ca83ff"));
    if(body.isEmpty() || h.isEmpty() || m.isEmpty() || panel.isEmpty() ||
        pixelPanel.top()<=body.bottom() || !pixelPanel.contains(h) ||
        !pixelPanel.contains(m)) return false;
    QApplication::processEvents();
    const auto repeated=widget.grabFramebuffer();
    return widget.vitalsPanelBounds()==panel &&
        colorBounds(repeated,QColor("#51f777"))==h &&
        colorBounds(repeated,QColor("#ca83ff"))==m;
}
static bool realModelPresentation(const QJsonObject &d) {
    OverlayWidget widget;
    widget.setModelPath(d["model"].toString(),false,float(d["pitch"].toDouble()),
        float(d["yaw"].toDouble()),d["clipPath"].toString(),float(d["renderSize"].toDouble()),
        float(d["viewportScale"].toDouble(1.)),d["animationClips"].toObject(),float(d["size"].toDouble(1.)),d["targetHeightPx"].toInt());
    auto visual=d["visual"].toObject();
    widget.setVisualSettings(visual);
    widget.setBattleFacing(true,true);
    widget.setEffects(false);
    widget.setProperty("previewTimeMs",2400);
    widget.show();
    if(!widget.rendererReady())return false;
    // Let deferred canvas fitting and resize settle before sampling the pose.
    for(int n=0;n<4;++n) { QApplication::processEvents(); widget.grabFramebuffer(); }
    const auto initial=widget.grabFramebuffer();
    const QRect body=alphaBounds(initial);
    const auto dpr=widget.devicePixelRatioF();
    const auto inside=[&](const QImage &frame,const QRect &b){
        return !b.isEmpty() && b.left()>1 && b.top()>1 &&
            b.right()<frame.width()-2 && b.bottom()<frame.height()-2;
    };
    if(!inside(initial,body)) {
        std::fprintf(stderr,"GLB idle clipped: %s bounds=%d,%d %dx%d frame=%dx%d\n",
            qPrintable(d["id"].toString()),body.x(),body.y(),body.width(),body.height(),initial.width(),initial.height());
        return false;
    }
    const auto initialPad=widget.canvasOriginOffset();
    visual["canvasPadding"]=512;
    widget.setVisualSettings(visual);
    for(int n=0;n<3;++n) { QApplication::processEvents(); widget.grabFramebuffer(); }
    const auto enlarged=widget.grabFramebuffer();
    const auto enlargedBody=alphaBounds(enlarged);
    const auto offset=widget.canvasOriginOffset()-initialPad;
    const QRect translated=body.translated(qRound(offset.x()*dpr),qRound(offset.y()*dpr));
    if(!inside(enlarged,enlargedBody) || std::abs(enlargedBody.width()-body.width())>3 ||
        std::abs(enlargedBody.height()-body.height())>3 ||
        std::abs(enlargedBody.x()-translated.x())>3 || std::abs(enlargedBody.y()-translated.y())>3) {
        std::fprintf(stderr,"GLB padding changed silhouette scale/position: %s\n",qPrintable(d["id"].toString()));
        return false;
    }
    if(d["id"]=="HellBiker") {
        // Select a real opaque model pixel, not a HUD label or the padded box.
        QPoint local;bool found=false;
        for(int y=enlargedBody.top();y<=enlargedBody.bottom()&&!found;++y)
            for(int x=enlargedBody.left();x<=enlargedBody.right();++x)
                if(enlarged.pixelColor(x,y).alpha()>200 &&
                   widget.visualShape().contains(QPoint(int(x/dpr),int(y/dpr)))) {
                    local=QPoint(int(x/dpr),int(y/dpr));found=true;break;
                }
        if(!found)return false;
        const QPoint global=widget.mapToGlobal(local);
        const QPoint delta(24,18);
        int moves=0;widget.onMoved=[&](QPoint){++moves;};
        QMouseEvent press(QEvent::MouseButtonPress,QPointF(local),QPointF(global),
            Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
        QApplication::sendEvent(&widget,&press);
        if(!widget.isDragging())return false;
        QMouseEvent move(QEvent::MouseMove,QPointF(local+delta),QPointF(global+delta),
            Qt::NoButton,Qt::LeftButton,Qt::NoModifier);
        QApplication::sendEvent(&widget,&move);
        QMouseEvent release(QEvent::MouseButtonRelease,QPointF(local),QPointF(global+delta),
            Qt::LeftButton,Qt::NoButton,Qt::NoModifier);
        QApplication::sendEvent(&widget,&release);
        if(!moves||widget.isDragging())return false;
    }
    widget.setVitals(74,78,42,45);
    const auto hud=widget.grabFramebuffer();
    const auto hp=colorBounds(hud,QColor("#51f777")),sp=colorBounds(hud,QColor("#ca83ff"));
    if(hp.isEmpty()||sp.isEmpty()||hp.top()-enlargedBody.bottom()>qRound(25*dpr)) {
        std::fprintf(stderr,"GLB vitals too far from idle silhouette: %s\n",qPrintable(d["id"].toString()));
        return false;
    }
    // Wings and weapons may extend asymmetrically beyond the actual body.
    const auto feet=widget.anatomicalFeetForTest();
    const double centerX=feet ? feet->x()*dpr : enlargedBody.center().x();
    if(std::abs(hp.center().x()-centerX)>qRound(5*dpr) ||
       std::abs(sp.center().x()-centerX)>qRound(5*dpr)) {
        std::fprintf(stderr,"GLB vitals not centered on anatomical anchor: %s\n",qPrintable(d["id"].toString()));
        return false;
    }
    const auto previousPos=widget.pos();
    widget.move(previousPos+QPoint(17,11));
    const auto moved=widget.grabFramebuffer();
    if(colorBounds(moved,QColor("#51f777")).center().x()!=hp.center().x() ||
       colorBounds(moved,QColor("#ca83ff")).center().x()!=sp.center().x())
        return false;
    widget.move(previousPos);
    // A changed pose can move the panel vertically, but it must remain
    // below the new silhouette and stable when that pose is repeated.
    widget.setAnimation("attack",.25);
    if(!currentPoseVitals(widget)) return false;
    return true;
}
// A normal idle model must retain a stable HUD in each direction, with
// both rows aligned to the body instead of the padded window.
static bool directionalVitals(const QJsonObject &d) {
    const auto previousRaster=qgetenv("DSP_RASTER_HUD");
    qputenv("DSP_RASTER_HUD","1");
    struct Restore { QByteArray value; ~Restore() {
        if(value.isNull())qunsetenv("DSP_RASTER_HUD");else qputenv("DSP_RASTER_HUD",value);
    }} restore{previousRaster};
    OverlayWidget widget;
    widget.setModelPath(d["model"].toString(),false,float(d["pitch"].toDouble()),
        float(d["yaw"].toDouble()),d["clipPath"].toString(),float(d["renderSize"].toDouble()),
        float(d["viewportScale"].toDouble(1.)),d["animationClips"].toObject(),float(d["size"].toDouble(1.)),d["targetHeightPx"].toInt());
    widget.setVisualSettings(d["visual"].toObject());
    widget.setEffects(false);
    widget.setWanderPose({},false,false,false);
    widget.setProperty("previewTimeMs",2400);
    widget.setAnimation("idle",0.);
    widget.setBattleFacing(true,false);
    widget.show();
    for(int n=0;n<4;++n){QApplication::processEvents();widget.grabFramebuffer();}
    if(!widget.rendererReady())return false;
    // Keep the test away from screen edges, where the HUD must be clamped.
    if(auto *screen=widget.screen())widget.move(screen->geometry().center()-widget.rect().center());
    const auto body=alphaBounds(widget.grabFramebuffer());
    const auto ratio=widget.devicePixelRatioF();
    widget.setVitals(74,78,42,45);
    auto frame=widget.grabFramebuffer();
    auto hp=colorBounds(frame,QColor("#51f777")),sp=colorBounds(frame,QColor("#ca83ff"));
    const auto close=[&](QRect ref,QRect health,QRect spirit,double centerX) {
        const int gap=health.top()-ref.bottom();
        return !ref.isEmpty()&&!health.isEmpty()&&!spirit.isEmpty() &&
            std::abs(health.center().x()-centerX)<=qRound(5*ratio) &&
            std::abs(spirit.center().x()-centerX)<=qRound(5*ratio) &&
            gap>=qRound(2*ratio) && gap<=qRound(14*ratio);
    };
    const auto idleFeet=widget.anatomicalFeetForTest();
    if(!close(body,hp,sp,idleFeet ? idleFeet->x()*ratio : body.center().x())) {
        std::fprintf(stderr,"Idle HUD separated from model: %s\n",qPrintable(d["id"].toString()));return false;
    }
    // A normal turn invalidates the idle reference; attack must not.
    widget.setBattleFacing(false,false);
    widget.grabFramebuffer();
    frame=widget.grabFramebuffer();
    hp=colorBounds(frame,QColor("#51f777"));sp=colorBounds(frame,QColor("#ca83ff"));
    if(hp.isEmpty()||sp.isEmpty())return false;
    // Compare a model-only reference rendered separately in the new facing.
    OverlayWidget reference;
    reference.setModelPath(d["model"].toString(),false,float(d["pitch"].toDouble()),
        float(d["yaw"].toDouble()),d["clipPath"].toString(),float(d["renderSize"].toDouble()),
        float(d["viewportScale"].toDouble(1.)),d["animationClips"].toObject(),float(d["size"].toDouble(1.)),d["targetHeightPx"].toInt());
    reference.setVisualSettings(d["visual"].toObject());
    reference.setEffects(false);reference.setWanderPose({},false,false,false);
    reference.setProperty("previewTimeMs",2400);reference.setAnimation("idle",0.);
    reference.setBattleFacing(false,false);reference.show();
    for(int n=0;n<4;++n){QApplication::processEvents();reference.grabFramebuffer();}
    reference.move(widget.pos()+widget.canvasOriginOffset()-reference.canvasOriginOffset());
    QApplication::processEvents();
    const auto refBody=alphaBounds(reference.grabFramebuffer()).translated(
        qRound((widget.canvasOriginOffset().x()-reference.canvasOriginOffset().x())*ratio),
        qRound((widget.canvasOriginOffset().y()-reference.canvasOriginOffset().y())*ratio));
    const auto turnedFeet=reference.anatomicalFeetForTest();
    const double turnedX=turnedFeet ? (turnedFeet->x()+widget.canvasOriginOffset().x()-reference.canvasOriginOffset().x())*ratio : refBody.center().x();
    if(!close(refBody,hp,sp,turnedX)) {
        std::fprintf(stderr,"Turned HUD separated from model: %s\n",qPrintable(d["id"].toString()));return false;
    }
    reference.hide();
    widget.setAnimation("attack",.25);
    return currentPoseVitals(widget);
}
// Test the actual X server bounding/clip and input shapes, not merely Qt's
// cached QRegion. Non-X11 builds still exercise model visibility and clicks.
static bool nativeShapeMatches(OverlayWidget &widget) {
#ifdef Q_OS_LINUX
    if(QGuiApplication::platformName()!=QStringLiteral("xcb")) return true;
    struct NativeRect {short x,y;unsigned short width,height;};
    using Open=void *(*)(const char*);
    using Close=int(*)(void*);
    using Query=int(*)(void*,unsigned long,int*,int*,int*,unsigned*,unsigned*,int*,int*,int*,unsigned*,unsigned*);
    using Rects=NativeRect *(*)(void*,unsigned long,int,int*,int*);
    using Free=int(*)(void*);
    QLibrary xlib("libX11.so.6"),shape("libXext.so.6");
    auto open=reinterpret_cast<Open>(xlib.resolve("XOpenDisplay"));
    auto close=reinterpret_cast<Close>(xlib.resolve("XCloseDisplay"));
    auto query=reinterpret_cast<Query>(shape.resolve("XShapeQueryExtents"));
    auto rects=reinterpret_cast<Rects>(shape.resolve("XShapeGetRectangles"));
    auto release=reinterpret_cast<Free>(xlib.resolve("XFree"));
    if(!open||!close||!query||!rects||!release)return false;
    void *display=open(nullptr);if(!display)return false;
    int bounding=0,clip=0,x=0,y=0,cx=0,cy=0;
    unsigned w=0,h=0,cw=0,ch=0;
    const auto size=widget.size()*widget.devicePixelRatioF();
    const bool queried=query(display,widget.winId(),&bounding,&x,&y,&w,&h,&clip,&cx,&cy,&cw,&ch);
    const bool extents=queried && !bounding && !clip && x==0 && y==0 && cx==0 && cy==0 &&
        w==unsigned(size.width()) && h==unsigned(size.height()) &&
        cw==w && ch==h;
    int count=0,order=0;
    auto *native=rects(display,widget.winId(),2,&count,&order);
    QRegion actual;
    if(native) {
        for(int n=0;n<count;++n)actual|=QRect(native[n].x,native[n].y,native[n].width,native[n].height);
        release(native);
    }
    close(display);
    QRegion expected;
    const auto dpr=widget.devicePixelRatioF();
    for(const QRect &band:widget.visualShape())
        expected|=QRectF(band.x()*dpr,band.y()*dpr,band.width()*dpr,band.height()*dpr).toAlignedRect();
    if(!extents || actual!=expected || expected.isEmpty()) {
        const QRect ab=actual.boundingRect(),eb=expected.boundingRect();
        std::fprintf(stderr,
            "X11 shape mismatch: queried=%d bounding=%d clip=%d boundingRect=%d,%d %ux%u clipRect=%d,%d %ux%u expectedWindow=%dx%d dpr=%.3f nativeRects=%d expectedRects=%d actualBounds=%d,%d %dx%d expectedBounds=%d,%d %dx%d missingRects=%d extraRects=%d\n",
            int(queried),bounding,clip,x,y,w,h,cx,cy,cw,ch,size.width(),size.height(),double(dpr),count,
            expected.rectCount(),ab.x(),ab.y(),ab.width(),ab.height(),eb.x(),eb.y(),eb.width(),eb.height(),
            expected.subtracted(actual).rectCount(),actual.subtracted(expected).rectCount());
    }
    return extents && actual==expected && !expected.isEmpty();
#else
    Q_UNUSED(widget);
    return true;
#endif
}
static bool affectedModelPresentation(const QJsonObject &d) {
    struct Restore {
        QByteArray input=qgetenv("DSP_X11_INPUT_SHAPE"),hud=qgetenv("DSP_RASTER_HUD");
        ~Restore(){if(input.isNull())qunsetenv("DSP_X11_INPUT_SHAPE");else qputenv("DSP_X11_INPUT_SHAPE",input);
                   if(hud.isNull())qunsetenv("DSP_RASTER_HUD");else qputenv("DSP_RASTER_HUD",hud);}
    } restore;
    qputenv("DSP_X11_INPUT_SHAPE","1");
    qputenv("DSP_RASTER_HUD","1");
    OverlayWidget widget;
    widget.setModelPath(d["model"].toString(),false,float(d["pitch"].toDouble()),
        float(d["yaw"].toDouble()),d["clipPath"].toString(),float(d["renderSize"].toDouble()),
        float(d["viewportScale"].toDouble(1.)),d["animationClips"].toObject(),float(d["size"].toDouble(1.)),d["targetHeightPx"].toInt());
    auto visual=d["visual"].toObject();
    widget.setVisualSettings(visual);widget.setEffects(false);
    widget.setWanderPose({},false,false,false);
    widget.setProperty("previewTimeMs",2400);
    widget.setBattleFacing(true,false);widget.show();
    for(int n=0;n<4;++n){QApplication::processEvents();widget.grabFramebuffer();}
    if(!widget.rendererReady())return false;
    for(int padding:{0,384}) {
        if(padding) {visual["canvasPadding"]=padding;widget.setVisualSettings(visual);}
        for(int n=0;n<4;++n){QApplication::processEvents();widget.grabFramebuffer();}
        for(bool right:{true,false}) {
            widget.setBattleFacing(right,false);
            for(double time:{0.,.35,.8}) {
                widget.setAnimation("idle",time);
                // Native window mutations run after the GL callback returns.
                // Drain the queued reset and capture the same deterministic
                // pose again before comparing pixels and server input shape.
                widget.grabFramebuffer();
                QApplication::processEvents();
                const auto frame=widget.grabFramebuffer();
                const auto body=alphaBounds(frame);
                const auto dpr=widget.devicePixelRatioF();
                const bool framebufferOK=body.width()>=8 && body.height()>=8 &&
                    body.left()>1 && body.top()>1 && body.right()<frame.width()-2 &&
                    body.bottom()<frame.height()-2 && frame.size()==widget.size()*dpr;
                const bool shapeOK=nativeShapeMatches(widget);
                if(!framebufferOK || !shapeOK) {
                    const QString id=d["id"].toString();
                    const QString dump=QStringLiteral("dsp-render-regression-%1.png").arg(id);
                    const bool saved=frame.save(dump);
                    std::fprintf(stderr,"Affected GLB: %s framebufferOK=%d shapeOK=%d padding=%d right=%d idleTime=%.3f frame=%dx%d body=%d,%d %dx%d window=%dx%d dpr=%.3f dump=%s saved=%d\n",
                        qPrintable(id),int(framebufferOK),int(shapeOK),padding,int(right),time,
                        frame.width(),frame.height(),body.x(),body.y(),body.width(),body.height(),
                        widget.width(),widget.height(),double(dpr),qPrintable(dump),int(saved));
                    return false;
                }
                // Check visibility and click response on an actual opaque pixel.
                QPoint local;bool found=false;
                for(int y=body.top();y<=body.bottom()&&!found;++y)
                    for(int x=body.left();x<=body.right();++x)
                        if(frame.pixelColor(x,y).alpha()>200 &&
                           widget.visualShape().contains(QPoint(int(x/dpr),int(y/dpr)))) {
                            local=QPoint(int(x/dpr),int(y/dpr));found=true;break;
                        }
                if(!found)return false;
                const QPoint global=widget.mapToGlobal(local);
                QMouseEvent press(QEvent::MouseButtonPress,QPointF(local),QPointF(global),Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
                QApplication::sendEvent(&widget,&press);
                const bool selected=widget.isDragging();
                QMouseEvent release(QEvent::MouseButtonRelease,QPointF(local),QPointF(global),Qt::LeftButton,Qt::NoButton,Qt::NoModifier);
                QApplication::sendEvent(&widget,&release);
                if(!selected || widget.isDragging()) {
                    std::fprintf(stderr,"Affected GLB selection failed: %s local=%d,%d selected=%d dragging=%d\n",
                        qPrintable(d["id"].toString()),local.x(),local.y(),int(selected),int(widget.isDragging()));
                    return false;
                }
            }
        }
    }
    if(auto *screen=widget.screen())widget.move(screen->geometry().center()-widget.rect().center());
    widget.setVitals(74,78,42,45);
    widget.setUnlockNotice("Desbloqueou: Freikugel, Deadly Fury, War Cry, Focus, Megidolaon, Mediarahan, Mana Refill");
    widget.showMoveName("MEGIDOLAON");
    widget.grabFramebuffer();
    QApplication::processEvents();
    const auto frame=widget.grabFramebuffer();
    const auto panel=colorBounds(frame,QColor(18,15,26)),gold=colorBounds(frame,QColor("#ffdf71"));
    const auto dpr=widget.devicePixelRatioF();
    if(panel.isEmpty()||gold.isEmpty()||!panel.adjusted(qRound(4*dpr),qRound(4*dpr),-qRound(4*dpr),-qRound(4*dpr)).contains(gold) ||
        panel.left()<1 || panel.right()>=frame.width()-1 || panel.top()<1 || panel.bottom()>=frame.height()-1) {
        std::fprintf(stderr,"Unlock panel clipped: %s\n",qPrintable(d["id"].toString()));return false;
    }
    return nativeShapeMatches(widget);
}
static bool protagonistFlyVisible(const QJsonObject &d) {
    OverlayWidget widget;
    widget.setModelPath(d["model"].toString(),false,float(d["pitch"].toDouble()),
        float(d["yaw"].toDouble()),d["clipPath"].toString(),float(d["renderSize"].toDouble()),
        float(d["viewportScale"].toDouble(1.)),d["animationClips"].toObject(),float(d["size"].toDouble(1.)),d["targetHeightPx"].toInt());
    widget.setVisualSettings(d["visual"].toObject());
    widget.setEffects(false);
    widget.setBattleFacing(true,true);
    widget.setProperty("previewTimeMs",2400);
    widget.show();
    for(int n=0;n<4;++n) { QApplication::processEvents(); widget.grabFramebuffer(); }
    if(!widget.rendererReady() || widget.canvasOriginOffset().x()>=768) {
        std::fprintf(stderr,"ProtagonistMosca renderer or canvas invalid\n");return false;
    }
    for(int ms : {1800,2000,2400,2800,3400,4000}) {
        widget.setProperty("previewTimeMs",ms);
        const auto frame=widget.grabFramebuffer();
        const auto body=alphaBounds(frame);
        if(body.width()<8 || body.height()<8 || body.left()<=1 || body.top()<=1 ||
           body.right()>=frame.width()-2 || body.bottom()>=frame.height()-2) {
            std::fprintf(stderr,"ProtagonistMosca absent or clipped at %d ms\n",ms);return false;
        }
    }
    return true;
}
static int renderedBodyHeight(const QJsonObject &d) {
    OverlayWidget widget;
    widget.setModelPath(d["model"].toString(),false,float(d["pitch"].toDouble()),
        float(d["yaw"].toDouble()),d["clipPath"].toString(),float(d["renderSize"].toDouble()),
        float(d["viewportScale"].toDouble(1.)),d["animationClips"].toObject(),
        float(d["size"].toDouble(1.)),d["targetHeightPx"].toInt());
    widget.setVisualSettings(d["visual"].toObject());
    widget.setEffects(false);
    widget.setProperty("previewTimeMs",2400);
    widget.show();
    for(int n=0;n<4;++n) { QApplication::processEvents(); widget.grabFramebuffer(); }
    return widget.rendererReady() ? alphaBounds(widget.grabFramebuffer()).height() : 0;
}
#ifdef Q_OS_LINUX
// Reproduce the reported 2D/3D flicker across several simultaneously visible
// contexts, then enlarge and restore each canvas without changing the pose.
static bool mixedFrameStability() {
    struct Restore {
        QByteArray isolate=qgetenv("DSP_LINUX_ISOLATED_FRAME"),
            input=qgetenv("DSP_X11_INPUT_SHAPE"),hud=qgetenv("DSP_RASTER_HUD");
        ~Restore(){
            if(isolate.isNull())qunsetenv("DSP_LINUX_ISOLATED_FRAME");else qputenv("DSP_LINUX_ISOLATED_FRAME",isolate);
            if(input.isNull())qunsetenv("DSP_X11_INPUT_SHAPE");else qputenv("DSP_X11_INPUT_SHAPE",input);
            if(hud.isNull())qunsetenv("DSP_RASTER_HUD");else qputenv("DSP_RASTER_HUD",hud);
        }
    } restore;
    qputenv("DSP_LINUX_ISOLATED_FRAME","1");
    qputenv("DSP_X11_INPUT_SHAPE","1");
    qputenv("DSP_RASTER_HUD","1");
    struct Entry {
        std::unique_ptr<OverlayWidget> widget;
        QJsonObject visual;
        QImage baseline;
    };
    std::vector<Entry> entries;
    const QString catalog=QStringLiteral(JACKFROST_SOURCE_DIR)+"/catalog/";
    for(const QString &path:{QStringLiteral("models/Roster2D/Alice/idle.png"),
        QStringLiteral("models/Doom/Zombieman/idle.png"),
        QStringLiteral("models/Doom/ArchVile/idle.png"),
        QStringLiteral("models/Doom/Imp/idle.png"),
        QStringLiteral("Thor"),QStringLiteral("Decarabia"),QStringLiteral("Abaddon"),QStringLiteral("Aciel")}) {
        QJsonObject d;
        if(path.endsWith(".png")) {
            if(!QFile::exists(QStringLiteral(JACKFROST_SOURCE_DIR)+"/"+path))continue;
            d["model"]=path;
        }
        else {
            QFile file(catalog+"characters/"+path+".json");
            if (!file.exists()) {
                std::fprintf(stderr,"Optional mixed-frame case absent: %s\n",qPrintable(path));
                continue;
            }
            if(!file.open(QIODevice::ReadOnly))return false;
            d=QJsonDocument::fromJson(file.readAll()).object();
        }
        Entry e;
        e.widget=std::make_unique<OverlayWidget>();
        auto &w=*e.widget;
        w.setModelPath(d["model"].toString(),false,float(d["pitch"].toDouble()),
            float(d["yaw"].toDouble()),d["clipPath"].toString(),float(d["renderSize"].toDouble()),
            float(d["viewportScale"].toDouble(1.)),d["animationClips"].toObject(),float(d["size"].toDouble(1.)),d["targetHeightPx"].toInt());
        e.visual=d["visual"].toObject();e.visual["canvasPadding"]=0;
        w.setVisualSettings(e.visual);
        w.setEffects(false);w.setWanderPose({},false,false,false);
        w.setAnimation("idle",0.);w.setBattleFacing(true,false);
        w.setProperty("previewTimeMs",2400);w.show();
        entries.push_back(std::move(e));
    }
    const auto settle=[&] {
        for(int n=0;n<4;++n){
            QApplication::processEvents();
            for(auto &e:entries)e.widget->grabFramebuffer();
        }
        QApplication::processEvents();
    };
    settle();
    for(auto &e:entries) {
        auto &w=*e.widget;
        if(!w.rendererReady() || !w.property("_dspIsolatedFrameReady").toBool())return false;
        if(auto *screen=w.screen())w.move(screen->geometry().center()-w.rect().center());
        w.setVitals(74,78,42,45);
    }
    settle();
    for(auto &e:entries) {
        e.baseline=e.widget->grabFramebuffer();
        if(alphaBounds(e.baseline).isEmpty() ||
           colorBounds(e.baseline,QColor("#51f777")).isEmpty() ||
           colorBounds(e.baseline,QColor("#ca83ff")).isEmpty())return false;
    }
    for(int cycle=0;cycle<8;++cycle) {
        for(auto &e:entries) {
            auto &w=*e.widget;
            const auto frame=w.grabFramebuffer();
            if(frame!=e.baseline || !w.property("_dspIsolatedFrameReady").toBool()) {
                const bool saved=frame.save(QStringLiteral("dsp-render-regression-mixed-%1.png").arg(cycle));
                std::fprintf(stderr,"Mixed frame changed at fixed pose, cycle=%d dump=%d\n",cycle,int(saved));
                return false;
            }
        }
        QApplication::processEvents();
        for(auto &e:entries)if(!nativeShapeMatches(*e.widget))return false;
    }
    for(auto &e:entries) {
        auto visual=e.visual;visual["canvasPadding"]=384;
        e.widget->setVisualSettings(visual);
    }
    settle();
    for(auto &e:entries) {
        const auto frame=e.widget->grabFramebuffer();
        const auto body=alphaBounds(frame);
        if(!e.widget->property("_dspIsolatedFrameReady").toBool() ||
           body.isEmpty() || body.left()<=1 || body.top()<=1 ||
           body.right()>=frame.width()-2 || body.bottom()>=frame.height()-2)return false;
        e.widget->setVisualSettings(e.visual);
    }
    settle();
    for(auto &e:entries) {
        if(e.widget->grabFramebuffer()!=e.baseline ||
           !e.widget->property("_dspIsolatedFrameReady").toBool()) {
            std::fprintf(stderr,"Mixed frame changed after resize round trip\n");return false;
        }
    }
    return true;
}
#endif

static bool actualNocturnePresentation() {
    const QString catalog=QStringLiteral(JACKFROST_SOURCE_DIR)+"/catalog/";
    const bool imported=QFile::exists(catalog+"nocturne-import-report.json");
    for(const QString &id: {QStringLiteral("Thor"),QStringLiteral("HellBiker"),QStringLiteral("Decarabia")}) {
        QFile file(catalog+"characters/"+id+".json");
        if(!file.exists()) {
            std::fprintf(stderr,"Optional GLB case absent: %s\n",qPrintable(id));
            continue;
        }
        if(!file.open(QIODevice::ReadOnly))return false;
        const auto d=QJsonDocument::fromJson(file.readAll()).object();
        if(d["animationClips"].toObject().isEmpty()) continue;
        if(!realModelPresentation(d)) {
            std::fprintf(stderr,"Actual GLB presentation regression: %s\n",qPrintable(id));return false;
        }
    }
    if(imported) {
        for(const QString &id:{QStringLiteral("Decarabia"),QStringLiteral("Abaddon"),QStringLiteral("Aciel")}) {
            QFile definition(catalog+"characters/"+id+".json");
            if(!definition.exists()) { std::fprintf(stderr,"Optional GLB case absent: %s\n",qPrintable(id)); continue; }
            if(!definition.open(QIODevice::ReadOnly) ||
               !affectedModelPresentation(QJsonDocument::fromJson(definition.readAll()).object()))return false;
        }
        for(const QString &id : {QStringLiteral("DemiFiend"),QStringLiteral("Principality")}) {
            QFile definition(catalog+"characters/"+id+".json");
            if(!definition.exists()) { std::fprintf(stderr,"Optional GLB case absent: %s\n",qPrintable(id)); continue; }
            if(!definition.open(QIODevice::ReadOnly) ||
                !directionalVitals(QJsonDocument::fromJson(definition.readAll()).object()))return false;
        }
        QFile file(catalog+"characters/ProtagonistMosca.json");
        if(file.exists()) {
            if(!file.open(QIODevice::ReadOnly)) return false;
            const auto fly = QJsonDocument::fromJson(file.readAll()).object();
            if(!protagonistFlyVisible(fly)) return false;
            QFile pixieFile(catalog+"characters/Pixie.json");
            if(!pixieFile.open(QIODevice::ReadOnly)) return false;
            const auto pixie = QJsonDocument::fromJson(pixieFile.readAll()).object();
            const int flyHeight = renderedBodyHeight(fly);
            const int pixieHeight = renderedBodyHeight(pixie);
            if(flyHeight <= 0 || pixieHeight <= 0 || flyHeight >= pixieHeight) {
                std::fprintf(stderr,"Mosquito rendered height %d is not below Pixie height %d\n",
                             flyHeight,pixieHeight);
                return false;
            }
        }
    }
    return true;
}
static bool summonAndMaskTest(const QString &path) {
    OverlayWidget widget;
    widget.setModelPath(path);
    widget.setProperty("previewTimeMs",600);
    widget.show();
    if(!widget.rendererReady()){std::fprintf(stderr,"Summon renderer not ready\n");return false;}
    const auto covered=[&](const QImage &frame) {
        if(frame.isNull())return false;
        const auto shape=widget.visualShape();
        const double dpr=widget.devicePixelRatioF();
        int count=0;
        for(int y=0;y<frame.height();++y)for(int x=0;x<frame.width();++x)
            if(frame.pixelColor(x,y).alpha()>48) {
                ++count;
                if(!shape.contains(QPoint(int(x/dpr),int(y/dpr))))return false;
            }
        return count>0;
    };
    for(int ms:{300,600,900,1000,1400,2400}) {
        widget.setProperty("previewTimeMs",ms);
        if(!covered(widget.grabFramebuffer())){std::fprintf(stderr,"Summon alpha mask mismatch at %d ms\n",ms);return false;}
    }
    widget.setEffects(false);
    widget.setProperty("previewTimeMs",950);
    const auto frame=widget.grabFramebuffer();
    QRectF body;
    const double dpr=widget.devicePixelRatioF();
    for(int y=0;y<frame.height();++y)for(int x=0;x<frame.width();++x)
        if(frame.pixelColor(x,y).alpha()>48)body|=QRectF(x/dpr,y/dpr,1./dpr,1./dpr);
    if(body.isEmpty()){std::fprintf(stderr,"Summon body empty at 950 ms\n");return false;}
    const auto pad=widget.canvasOriginOffset();
    const QPointF ground=widget.summonGroundBounds().center();
    std::fprintf(stderr,"Summon body center %.2f bottom %.2f; lightning anchor %.2f %.2f\n",body.center().x(),body.bottom(),ground.x(),ground.y());
    return std::abs(body.center().x()-ground.x())<=3. && std::abs(body.bottom()-ground.y())<=3.;
}
static bool unlockNoticeTest(const QString &path) {
    OverlayWidget widget;
    widget.setModelPath(path);
    widget.setProperty("previewTimeMs",2400);
    widget.show();
    if (!widget.rendererReady()) return false;
    widget.setUnlockNotice("Desbloqueou: Mabufu, Cura");
    auto frame=widget.grabFramebuffer();
    if (widget.activeUnlockNotice().isEmpty() ||
        !dsp::test::containsColor(frame,QColor("#ffdf71"))) return false;
    QElapsedTimer timer; timer.start();
    while (timer.elapsed()<5100) {
        // Simulate the repeated calls from battle presentation.
        widget.setUnlockNotice("Desbloqueou: Mabufu, Cura");
        QApplication::processEvents();
        QThread::msleep(20);
    }
    if (!widget.activeUnlockNotice().isEmpty()) return false;
    frame=widget.grabFramebuffer();
    if (dsp::test::containsColor(frame,QColor("#ffdf71"))) return false;
    widget.setUnlockNotice({});
    widget.setUnlockNotice("Desbloqueou: Bufu");
    if (widget.activeUnlockNotice().isEmpty()) return false;
    widget.setUnlockNotice({});
    if (!widget.activeUnlockNotice().isEmpty()) return false;
    widget.setVitals(74,78,42,45);
    auto bounds=[](const QImage &img,const QColor &color) {
        QRect b;for(int y=0;y<img.height();++y)for(int x=0;x<img.width();++x)
            if(img.pixelColor(x,y)==color)b|=QRect(x,y,1,1);
        return b;
    };
    widget.setAnimation("idle",0.);
    const auto idle=widget.grabFramebuffer();
    const auto hp=bounds(idle,QColor("#51f777")),sp=bounds(idle,QColor("#ca83ff"));
    if(hp.isEmpty()||sp.isEmpty())return false;
    widget.setAnimation("attack",.4);
    if(!currentPoseVitals(widget)) return false;
    const auto attackFrame=widget.grabFramebuffer();
    const auto attackHp=bounds(attackFrame,QColor("#51f777"));
    const auto attackSp=bounds(attackFrame,QColor("#ca83ff"));
    for(const QString &label:{"CRÍTICO","WEAK"}) {
        widget.showImpact(12,false,label);
        const auto frame=widget.grabFramebuffer();
        if(!dsp::test::containsColor(frame,QColor("#ffd36b")))return false;
        if(bounds(frame,QColor("#51f777"))!=attackHp || bounds(frame,QColor("#ca83ff"))!=attackSp)return false;
    }
    return true;
}
#ifdef Q_OS_WIN
static bool nativeSurfaceTest() {
    const unsigned char rgba[] = { 10,20,30,40, 90,80,70,0, 50,40,30,60, 4,3,2,255 };
    const unsigned char expected[] = { 30,40,50,60, 2,3,4,255, 30,20,10,40, 0,0,0,0 };
    unsigned char converted[sizeof rgba]{};
    dsp::WindowsLayeredSurface::copyPixels(rgba, converted, 2, 2);
    if (std::memcmp(converted, expected, sizeof expected)) return false;
    dsp::WindowsLayeredSurface surface;
    bool mouse = false;
    surface.setInput([&](HWND, UINT msg, WPARAM, LPARAM) -> std::optional<LRESULT> {
        if (msg == WM_LBUTTONDOWN) { mouse = true; return 0; }
        return std::nullopt;
    });
    if (!surface.present(rgba, 2, 2, POINT{10,10})) return false;
    const HWND handle = surface.handle();
    if (!handle || !IsWindowVisible(handle)) return false;
    SendMessageW(handle, WM_LBUTTONDOWN, MK_LBUTTON, 0);
    if (!mouse || !surface.present(rgba, 2, 2, POINT{20,30}) || handle != surface.handle()) return false;
    RECT position{};
    if (!GetWindowRect(handle, &position) || position.left != 20 || position.top != 30) return false;
    surface.hide();
    return !IsWindowVisible(handle);
}
static bool independentRender(const QString &path) {
    OverlayWidget widget;
    widget.setModelPath(path);
    widget.move(80, 80);
    widget.show();
    QElapsedTimer timer;
    auto waitFrames = [&](quint64 count, int timeout) {
        timer.restart();
        while (widget.independentFramesPresented() < count && timer.elapsed() < timeout) {
            QApplication::processEvents();
            QThread::msleep(10);
        }
        return widget.independentPresentationActive() && widget.independentFramesPresented() >= count;
    };
    if (!waitFrames(3, 10000)) return false;
    timer.restart();
    while (timer.elapsed()<1800) { QApplication::processEvents(); QThread::msleep(10); }
    if (!widget.independentPresentationActive()) return false;
    if (qEnvironmentVariableIntValue("DSP_WINDOWS_INDEPENDENT_PBO") == 1 &&
        widget.independentPboFramesConsumed() == 0) {
        std::fprintf(stderr, "Independent PBO never consumed a frame: %s\n", qPrintable(path));
        return false;
    }
    const auto frame = widget.grabFramebuffer();
    if (frame.isNull()) return false;
    bool visible = false;
    for (int y=0; y<frame.height() && !visible; ++y)
        for (int x=0; x<frame.width(); ++x)
            if (frame.pixelColor(x,y).alpha() > 20) { visible = true; break; }
    if (!visible || !widget.isVisible() || widget.updatesEnabled() || widget.mask().contains(QPoint(0,0))) return false;
    const auto hwnd = reinterpret_cast<HWND>(widget.independentWindowId());
    if (!hwnd || !IsWindowVisible(hwnd)) return false;
    const auto shape = widget.visualShape();
    QPoint point;
    bool found = false;
    for (const QRect &band : shape) {
        if (widget.rect().contains(band.center())) { point = band.center(); found = true; break; }
    }
    if (!found) return false;
    const qreal dpr = widget.devicePixelRatioF();
    const LPARAM lp = MAKELPARAM(qRound(point.x()*dpr), qRound(point.y()*dpr));
    int clicks = 0, doubles = 0;
    widget.onClick = [&] { ++clicks; };
    widget.onDoubleClick = [&] { ++doubles; };
    SendMessageW(hwnd, WM_LBUTTONDOWN, MK_LBUTTON, lp);
    SendMessageW(hwnd, WM_LBUTTONUP, 0, lp);
    SendMessageW(hwnd, WM_LBUTTONDBLCLK, MK_LBUTTON, lp);
    SendMessageW(hwnd, WM_LBUTTONUP, 0, lp);
    if (clicks != 2 || doubles != 1 || widget.isDragging()) return false;
    // Verify the HUD on the independent FBO (not Qt's hidden backing FBO).
    widget.setVitals(74,78,42,45);
    auto before = widget.independentFramesPresented();
    if (!waitFrames(before+2, 4000)) return false;
    const auto baseline = widget.grabFramebuffer();
    if (!dsp::test::containsColor(baseline, QColor("#51f777")) ||
        !dsp::test::containsColor(baseline, QColor("#ca83ff"))) {
        std::fprintf(stderr, "Independent HP/SP HUD missing\n");
        return false;
    }
    widget.showImpact(4,false);
    before = widget.independentFramesPresented();
    // HUD state changes must bypass the idle PBO pipeline immediately.
    if (!waitFrames(before+1, 700) ||
        !dsp::test::impactAboveModel(baseline,widget.grabFramebuffer(),QColor("#ff4747"))) return false;
    widget.showImpact(0,true);
    before = widget.independentFramesPresented();
    if (!waitFrames(before+1, 700) ||
        !dsp::test::impactAboveModel(baseline,widget.grabFramebuffer(),QColor("#bdbdbd"))) return false;
    before = widget.independentFramesPresented();
    widget.move(widget.pos()+QPoint(12,8));
    if (!waitFrames(before+2, 4000)) return false;
    widget.hide();
    before = widget.independentFramesPresented();
    timer.restart();
    while (timer.elapsed()<150) { QApplication::processEvents(); QThread::msleep(10); }
    if (widget.independentFramesPresented()!=before || IsWindowVisible(hwnd)) return false;
    widget.show();
    return waitFrames(before+2, 4000) && IsWindowVisible(hwnd) && widget.independentWindowId() == reinterpret_cast<quintptr>(hwnd);
}
#endif

static QRect changedColorBounds(const QImage &body, const QImage &hud, const QColor &color) {
    if (body.size() != hud.size()) return {};
    const auto before = body.convertToFormat(QImage::Format_ARGB32);
    const auto after = hud.convertToFormat(QImage::Format_ARGB32);
    const QRgb target = color.rgba();
    QRect result;
    for (int y = 0; y < after.height(); ++y) {
        const auto *a = reinterpret_cast<const QRgb *>(after.constScanLine(y));
        const auto *b = reinterpret_cast<const QRgb *>(before.constScanLine(y));
        for (int x = 0; x < after.width(); ++x)
            if (a[x] == target && b[x] != target) result |= QRect(x,y,1,1);
    }
    return result;
}
static QRect modelAlphaBounds(const QImage &image) {
    const auto frame = image.convertToFormat(QImage::Format_ARGB32);
    int l=frame.width(), r=-1, t=frame.height(), b=-1;
    for (int y=0; y<frame.height(); ++y) {
        const auto *row = reinterpret_cast<const QRgb *>(frame.constScanLine(y));
        for (int x=0; x<frame.width(); ++x)
            if (qAlpha(row[x])>48) {
                l=std::min(l,x); r=std::max(r,x); t=std::min(t,y); b=std::max(b,y);
            }
    }
    return r>=l && b>=t ? QRect(QPoint(l,t), QPoint(r,b)) : QRect{};
}
static bool rosterCharacter(const dsp::DemonSpecies &s) {
    OverlayWidget widget;
    widget.setWindowTitle("DSP roster test: "+s.id);
    widget.setProperty("captureBodyBeforeHud",true);
    const auto fail = [&](const char *reason, const QString &action=QString()) {
        std::fprintf(stderr,"  FAIL %s: %s %s\n",qPrintable(s.id),reason,qPrintable(action));
        return false;
    };
    widget.setModelPath(s.model,s.isStatic(),s.pitch,s.yaw,s.clipPath,
                        s.renderSize,s.viewportScale,s.animationClips,s.size,s.targetHeightPx);
    widget.setVisualSettings(s.visual);
    widget.setSpriteDefinitions(s.spriteActions,s.moveAnimations);
    widget.setInteractionAnchors(s.interaction);
    widget.setEffects(false);
    widget.setWanderPose({},false,false,false);
    widget.setBattleFacing(true,true);
    widget.setAnimation("idle",0.);
    // Begin before reveal. A test that starts at 2400ms cannot catch
    // a size jump between the summon animation and idle.
    widget.setProperty("previewTimeMs",600);
    widget.show();
    QElapsedTimer timer; timer.start();
    while (!widget.rendererReady() && timer.elapsed()<5000) {
        QApplication::processEvents(); QThread::msleep(10);
    }
    if (!widget.rendererReady()) return fail("renderer initialization");
    const auto settle = [&]() {
        for(int i=0;i<4;++i) {
            QApplication::processEvents();
            widget.grabFramebuffer();
        }
        return widget.grabFramebuffer();
    };
    settle();
    if (auto *screen=widget.screen())
        widget.move(screen->availableGeometry().center()-widget.rect().center());
    if (!widget.targetHeightReady()) return fail("height not prepared before reveal");
    const double fixedScale=widget.referenceHeightScale();
    const auto scaleStable=[&]() {
        return widget.targetHeightReady() &&
            std::abs(widget.referenceHeightScale()-fixedScale)<1.e-9;
    };
    bool ok=true;
    if (s.targetHeightPx>0) {
        const double expected=widget.effectiveReferenceHeight();
        int fullHeight=0;
        // The summon clock advances independently of the pose clock. The
        // latter is frozen ONLY for this shape-continuity comparison.
        widget.setProperty("previewPoseTimeMs",1600);
        // Hold the same idle pose across the reveal and the intro boundary.
        // Natural motion is not a size change: the reference factor must be
        // identical even when the animated bounding box is different.
        for (int ms : {790,820,850,880,910,940,980,1020,1100,1300,1550,1590,1600,1610,1650}) {
            widget.setProperty("previewTimeMs",ms);
            widget.setAnimation("idle",0.);
            const auto frame=settle();
            const int height=qRound(modelAlphaBounds(frame).height()/widget.devicePixelRatioF());
            if (!scaleStable()) { fail("reference scale changed during summon",QString::number(ms)); ok=false; }
            if (ms==790) fullHeight=height;
            if (std::abs(height-fullHeight)>std::max(5,qRound(fullHeight*.12))) {
                std::fprintf(stderr,"  FAIL %s: discontinuous summon height at %dms: %d -> %d px\n",
                    qPrintable(s.id),ms,fullHeight,height); ok=false;
            }
            if (ms==1600 && (height<=0 || std::abs(height-expected)>std::max(5.,expected*.12))) {
                std::fprintf(stderr,"  FAIL %s: summon height %d px, reference %.1f px\n",
                    qPrintable(s.id),height,expected); ok=false;
            }
        }
        if (expected<=0 || expected>s.targetHeightPx+.1) {
            fail("invalid calibrated reference height"); ok=false;
        }
    }
    widget.setProperty("previewPoseTimeMs",QVariant());
    widget.setProperty("previewTimeMs",2400);
    widget.setAnimation("idle",0.);
    auto idle=settle();
    if (idle.isNull() || modelAlphaBounds(idle).isEmpty()) return fail("empty idle frame");
    // Use the production collision region of each rendered asset, in both directions.
    for(bool right:{true,false}) {
        widget.setBattleFacing(right,true);settle();
        const auto region=widget.itemCollisionRegion();
        if(region.isEmpty()) return fail("empty item collision region");
        const auto box=region.boundingRect();
        for(int pickup=0;pickup<2;++pickup) {
            dsp::ItemFall item;item.position=QPointF(box.center().x()-14,box.top()-100);
            bool collected=false;
            for(int n=0;n<100 && !collected;++n) collected=dsp::itemTouchesBody(item.advance(.033,box.bottom()+100),region);
            if(!collected) return fail("item missed character during fall");
        }
        if(dsp::itemTouchesBody(QRectF(box.right()+10,box.top(),28,box.height()),region)) return fail("item collected without contact");
    }
    // A body-only framebuffer is measured independently of the HUD. Use the
    // rectangles actually passed to QPainter::fillRect, not the colored text
    // alone: black panel padding can overlap a model even if its glyphs do not.
    const auto checkHud = [&](const QImage &, const QString &phase, bool repeat) {
        widget.setVitals(s.stats.hp,s.stats.hp,s.stats.mp,s.stats.mp);
        const auto frame=settle();
        const QImage bodyFrame=widget.bodyBeforeHudForTest();
        const QRect body=modelAlphaBounds(bodyFrame);
        if (body.isEmpty()) { widget.clearVitals(); return fail("empty body for HUD check",phase); }
        const QRect panel=widget.vitalsPanelBounds();
        const qreal dpr=widget.devicePixelRatioF();
        const QRect panelPixels=QRectF(panel.x()*dpr,panel.y()*dpr,
                                      panel.width()*dpr,panel.height()*dpr).toAlignedRect();
        const auto hp=changedColorBounds(bodyFrame,frame,QColor("#51f777"));
        const auto sp=changedColorBounds(bodyFrame,frame,QColor("#ca83ff"));
        const auto black=changedColorBounds(bodyFrame,frame,QColor(Qt::black)).intersected(panelPixels);
        const auto *display=widget.screen();
        const QRect globalPanel(widget.hudFrameOriginForTest()+panel.topLeft(),panel.size());
        const int gap=panelPixels.top()-body.bottom()-1;
        const bool separate = !panel.isEmpty() && gap>=1;
        const bool contained = display && widget.rect().contains(panel) &&
                               dsp::desktopGroundArea(display->availableGeometry(),display->geometry()).contains(globalPanel);
        const auto blackAt = [&](QPoint point) {
            return frame.rect().contains(point) && frame.pixelColor(point)==QColor(Qt::black);
        };
        const bool painted = !hp.isEmpty() && !sp.isEmpty() && !black.isEmpty() &&
                             blackAt(QPoint(panelPixels.center().x(),panelPixels.top())) &&
                             blackAt(QPoint(panelPixels.center().x(),panelPixels.bottom())) &&
                             panelPixels.contains(hp) && panelPixels.contains(sp) &&
                             panelPixels.contains(black) && sp.top()>hp.bottom();
        bool pass=separate && contained && painted && bodyFrame.size()==frame.size();
        if (!pass) {
            std::fprintf(stderr,
                "  FAIL %s: HUD %s bodyBottom=%d panelTop=%d panelBottom=%d gap=%d px "
                "panelGlobal=%d,%d %dx%d separate=%d inside=%d painted=%d\n",
                qPrintable(s.id),qPrintable(phase),body.bottom(),panelPixels.top(),
                panelPixels.bottom(),gap,globalPanel.x(),globalPanel.y(),
                globalPanel.width(),globalPanel.height(),int(separate),int(contained),int(painted));
        }
        if (repeat) {
            for(int i=0;i<6;++i) {
                QApplication::processEvents();
                const auto next=widget.grabFramebuffer();
                const auto nextBody=widget.bodyBeforeHudForTest();
                const QRect nextBounds=modelAlphaBounds(nextBody);
                const QRect nextPanel=widget.vitalsPanelBounds();
                const QRect nextPixels=QRectF(nextPanel.x()*dpr,nextPanel.y()*dpr,
                    nextPanel.width()*dpr,nextPanel.height()*dpr).toAlignedRect();
                const auto nextHp=changedColorBounds(nextBody,next,QColor("#51f777"));
                const auto nextSp=changedColorBounds(nextBody,next,QColor("#ca83ff"));
                const QRect nextGlobal(widget.hudFrameOriginForTest()+nextPanel.topLeft(),nextPanel.size());
                if(nextBounds.isEmpty() || nextPixels.top()<=nextBounds.bottom() ||
                    nextHp.isEmpty() || nextSp.isEmpty() || !nextPixels.contains(nextHp) ||
                    !nextPixels.contains(nextSp) || nextHp.bottom()>=nextSp.top() ||
                    !dsp::desktopGroundArea(display->availableGeometry(),display->geometry()).contains(nextGlobal) ||
                    std::abs((nextPixels.top()-nextBounds.bottom())-(panelPixels.top()-body.bottom()))>1 ||
                    nextHp.translated(-nextPixels.topLeft())!=hp.translated(-panelPixels.topLeft()) ||
                    nextSp.translated(-nextPixels.topLeft())!=sp.translated(-panelPixels.topLeft())) {
                    fail("HP/SP panel changed at fixed pose",phase); pass=false; break;
                }
            }
        }
        widget.clearVitals();
        return pass;
    };
    for (bool right : {true,false}) {
        widget.clearVitals();
        widget.setBattleFacing(right,true);
        widget.setProperty("previewTimeMs",2400);
        widget.setAnimation("idle",0.);
        auto bodyFrame=settle();
        auto body=modelAlphaBounds(bodyFrame);
        auto *screen=widget.screen();
        if (!screen || body.isEmpty()) {
            fail("missing idle silhouette or screen"); ok=false; continue;
        }
        const QRect area=dsp::desktopGroundArea(screen->availableGeometry(),screen->geometry());
        const qreal dpr=widget.devicePixelRatioF();
        const QString direction=right ? "right" : "left";
        widget.setDesktopPosition(area.center()-QPoint(qRound(body.center().x()/dpr),qRound(body.center().y()/dpr))+widget.canvasOriginOffset());
        bodyFrame=settle();
        if (!checkHud(bodyFrame,"raised idle "+direction,true)) ok=false;
        // Simulate a normal fall using the same limits and movement state as
        // the service. Sample the raised, descending and landed positions.
        if (!s.airborne) {
            const auto footprint=OverlayWidget::spawnBounds(s.viewportScale);
            const QRect nominal(QPoint(area.left()-footprint.left(),area.top()-footprint.top()),
                                QPoint(area.right()-footprint.right(),area.bottom()-footprint.bottom()));
            const int foot=widget.logicalVitalsFoot();
            if (foot<0) { fail("missing resting foot reference",direction); ok=false; }
            const int ground=dsp::hudSafeGround(nominal,area.bottom(),foot);
            if(foot>=0 && ground+foot!=area.bottom()-dsp::VitalsPanelDepth && ground!=nominal.top()) {fail("inconsistent ground plane",direction);ok=false;}
            QRect movement=nominal;
            movement.setBottom(ground);
            const QPoint pad=widget.canvasOriginOffset();
            const int x=area.center().x()-qRound(body.center().x()/dpr);
            QPoint position(x+pad.x(),std::max(movement.top(),ground-160));
            dsp::WanderState falling;
            QRandomGenerator random(1234u);
            widget.setDesktopPosition(position);
            if (!checkHud(settle(),"fall start "+direction,false)) ok=false;
            bool sampledDescent=false;
            for(int tick=0;tick<120 && position.y()<ground;++tick) {
                falling.advance(position,movement,false,false,false,80.,.033,random);
                widget.setDesktopPosition(position);
                if (!sampledDescent && position.y()>=ground-80 && position.y()<ground) {
                    if (!checkHud(settle(),"descending "+direction,false)) ok=false;
                    sampledDescent=true;
                }
            }
            if (position.y()!=ground) { fail("fall failed to reach ground",direction); ok=false; }
            widget.setDesktopPosition(position);
            if (!checkHud(settle(),"landed idle "+direction,true)) ok=false;

            // Run through changing idle phases and real movement ticks at
            // the floor. Re-read the current physical anchor on every tick,
            // as Service::tickWander does. Also compare the global visual
            // root, not the animated feet or a frozen screenshot.
            widget.setVitals(s.stats.hp,s.stats.hp,s.stats.mp,s.stats.mp);
            const int landedY=position.y();
            const int stableFoot=widget.logicalVitalsFoot();
            int minRoot=widget.presentedLogicalY(),maxRoot=minRoot;
            int minPhysical=landedY,maxPhysical=landedY;
            int lastRoot=minRoot, lastDirection=0, reversals=0;
            int minSpriteContact=std::numeric_limits<int>::max(),maxSpriteContact=std::numeric_limits<int>::min();
            const double cycle=std::max(.1,s.clipDurations.value("idle",2.));
            for (int frame=0;frame<48;++frame) {
                const double time=cycle*(frame%24)/24.;
                widget.setProperty("previewTimeMs",2400+qRound(time*1000));
                const QString action=frame>=24 && s.animations.contains("walk")
                    ? QStringLiteral("walk") : QStringLiteral("idle");
                widget.setAnimation(action,time);
                QRect current=nominal;
                current.setBottom(dsp::hudSafeGround(nominal,area.bottom(),widget.logicalVitalsFoot()));
                falling.advance(position,current,false,true,false,80.,.033,random);
                widget.setDesktopPosition(position);
                QApplication::processEvents();
                widget.grabFramebuffer();
                const auto panel=widget.vitalsPanelBounds();
                const auto anatomy=widget.anatomicalBoundsForTest();
                const auto feet=widget.anatomicalFeetForTest();
                const auto visible=area.translated(-widget.hudFrameOriginForTest()).intersected(widget.rect());
                const double anchor=feet?feet->x():anatomy.center().x();
                // A centered panel is required wherever it physically fits.
                // Near a canvas/monitor edge the closest fully visible center is required.
                const double lo=visible.left()+panel.width()/2.;
                const double hi=visible.right()+1-panel.width()/2.;
                const double expected=lo<=hi?std::clamp(anchor,lo,hi):visible.center().x();
                if(panel.isEmpty() || !anatomy.isValid() || !visible.contains(panel) || std::abs(panel.center().x()-expected)>3.) {
                    std::fprintf(stderr,"  HUD anchor %.2f expected %.2f actual %d panel %d..%d visible %d..%d\n",anchor,expected,panel.center().x(),panel.left(),panel.right(),visible.left(),visible.right());
                    fail("moving HUD horizontal drift",QString::number(frame)); ok=false;
                }
                if(s.model.endsWith(".png",Qt::CaseInsensitive)) {
                    const int contact=widget.logicalVisualBounds().bottom();
                    minSpriteContact=std::min(minSpriteContact,contact);
                    maxSpriteContact=std::max(maxSpriteContact,contact);
                }
                const int root=widget.presentedLogicalY();
                minRoot=std::min(minRoot,root);maxRoot=std::max(maxRoot,root);
                minPhysical=std::min(minPhysical,position.y());maxPhysical=std::max(maxPhysical,position.y());
                const int direction=(root>lastRoot)-(root<lastRoot);
                if (direction && lastDirection && direction!=lastDirection) ++reversals;
                if (direction) lastDirection=direction;
                lastRoot=root;
            }
            if(s.model.endsWith(".png",Qt::CaseInsensitive) && maxSpriteContact-minSpriteContact>2) {
                fail("grounded sprite contact drift",direction);ok=false;
            }
            if (minPhysical!=maxPhysical || widget.logicalVitalsFoot()!=stableFoot ||
                reversals || maxRoot-minRoot>1) {
                std::fprintf(stderr,"  FAIL %s: stationary vertical drift %s physical=%d..%d visual=%d..%d reversals=%d\n",
                    qPrintable(s.id),qPrintable(direction),minPhysical,maxPhysical,minRoot,maxRoot,reversals);
                ok=false;
            }
            widget.clearVitals();
        }
        // Keep the character at its landing position (or centered when
        // airborne). The HUD must remain below the silhouette in each action.
        for (const auto &action : s.animations) {
            bool visible=false;
            const double duration=std::max(.1,s.clipDurations.value(action,1.));
            for (double fraction : {.05,.35,.7}) {
                const double time=duration*fraction;
                widget.clearVitals();
                widget.setProperty("previewTimeMs",2400+qRound(time*1000));
                widget.setAnimation(action,time);
                const auto frame=settle();
                if (!scaleStable()) { fail("reference scale changed during animation",action); ok=false; }
                if (frame.isNull() || modelAlphaBounds(frame).isEmpty()) continue;
                if (s.targetHeightPx>0 && action!="exorcise") {
                    // Compare the *same pose* on repeated frames to catch
                    // hidden recalibration, not legitimate animated extension.
                    const auto repeat=widget.grabFramebuffer();
                    const auto first=modelAlphaBounds(frame), next=modelAlphaBounds(repeat);
                    if (next.isEmpty() || std::abs(first.width()-next.width())>2 ||
                        std::abs(first.height()-next.height())>2 || !scaleStable()) {
                        fail("size changed at fixed animation pose",action); ok=false;
                    }
                }
                visible=true;
                const QString phase=action+" "+direction+" t="+QString::number(time,'f',3);
                if (!checkHud(frame,phase,false)) ok=false;
            }
            if (!visible && action!="exorcise") {
                fail("empty action in all sampled frames",action);
                ok=false;
            }
        }
    }
    widget.hide();
    return ok;
}
static bool allRosterPresentation() {
    dsp::DemonCatalog catalog;
    QString error;
    if (!catalog.load(QStringLiteral(JACKFROST_SOURCE_DIR)+"/catalog/demons.json",&error)) {
        std::fprintf(stderr,"Cannot load roster: %s\n",qPrintable(error)); return false;
    }
    auto ids=catalog.ids();
    const QString filter=qEnvironmentVariable("DSP_ROSTER_FILTER");
    if (!filter.isEmpty()) {
        const auto requested=filter.split(',',Qt::SkipEmptyParts);
        QStringList selected;
        for (const auto &id : requested) {
            if (!ids.contains(id.trimmed())) {
                std::fprintf(stderr,"Requested roster ID absent: %s\n",qPrintable(id));
                return false;
            }
            if (!selected.contains(id.trimmed())) selected<<id.trimmed();
        }
        ids=selected;
    }
    QStringList failures;
    int index=0;
    for(const auto &id : ids) {
        std::fprintf(stderr,"[%d/%d] %s\n",++index,int(ids.size()),qPrintable(id));
        const auto *species=catalog.find(id);
        if (species && species->targetHeightPx<=0 && qEnvironmentVariableIntValue("DSP_REQUIRE_TARGET_HEIGHT")==1) {
            std::fprintf(stderr,"  FAIL %s: missing targetHeightPx in the individual JSON\n",qPrintable(id));
            failures<<id;
            continue;
        }
        if (!species || species->id!=id || !rosterCharacter(*species)) failures<<id;
        else std::fprintf(stderr,"  PASS %s\n",qPrintable(id));
        QApplication::processEvents();
    }
    std::fprintf(stderr,"Roster rendering: %d/%d passed; failed: %s\n",
        int(ids.size()-failures.size()),int(ids.size()),qPrintable(failures.join(", ")));
    if (ids.isEmpty()) std::fprintf(stderr,"Empty active roster: no characters to render.\n");
    return failures.isEmpty();
}

// Compare actual opaque body pixels, not the dimensions of the window.
static bool characterSizePresentation(const QString &path) {
    const auto measure=[&](int height) {
        OverlayWidget widget;
        widget.setModelPath(path,false,0,0,{},0,1,{},1,height);
        widget.setEffects(false);
        widget.setProperty("previewTimeMs",2400);
        widget.setBattleFacing(true,true);
        widget.setAnimation("idle",0.);
        widget.show();
        if (!widget.rendererReady()) return QRect{};
        for (int n=0;n<4;++n) {
            QApplication::processEvents();
            widget.grabFramebuffer();
        }
        if (auto *screen=widget.screen())
            widget.move(screen->availableGeometry().center()-widget.rect().center());
        for (int n=0;n<4;++n) {
            QApplication::processEvents();
            widget.grabFramebuffer();
        }
        const auto body=modelAlphaBounds(widget.grabFramebuffer());
        const double dpr=widget.devicePixelRatioF();
        return QRect(0,0,qRound(body.width()/dpr),qRound(body.height()/dpr));
    };
    const auto small=measure(80);
    const auto large=measure(140);
    if (small.isEmpty() || large.isEmpty() ||
        std::abs(small.height()-80)>12 || std::abs(large.height()-140)>18 ||
        std::abs(double(small.width())/small.height()-double(large.width())/large.height())>.18) {
        std::fprintf(stderr,"JSON size rendering regression %s: small=%dx%d large=%dx%d\n",
            qPrintable(path),small.width(),small.height(),large.width(),large.height());
        return false;
    }
    std::fprintf(stderr,"JSON size rendering verified %s: %dx%d -> %dx%d\n",
        qPrintable(path),small.width(),small.height(),large.width(),large.height());
    return true;
}
// Focused regression using the real Nocturne catalog and renderers.
static bool summonAnatomyRegression() {
    dsp::DemonCatalog catalog;
    QString error;
    if (!catalog.load(QStringLiteral(JACKFROST_SOURCE_DIR)+"/catalog/demons.json",&error)) {
        std::fprintf(stderr,"Catalog: %s\n",qPrintable(error));return false;
    }
    const auto *cerberus=catalog.find("Cerberus"), *thor=catalog.find("Thor");
    if(!cerberus || !thor || cerberus->targetHeightPx>=thor->targetHeightPx ||
       cerberus->targetHeightPx>100) return false;
    for(const auto &id:catalog.ids()) {
        const auto *s=catalog.find(id);
        if((s->animations.contains("fly") || s->animations.contains("float")) && !s->airborne) {
            std::fprintf(stderr,"Flight animation without airborne: %s\n",qPrintable(id));return false;
        }
    }
    for(const QString &id: {QStringLiteral("Dionysus"),QStringLiteral("Decarabia"),QStringLiteral("Kaiwan"),QStringLiteral("Mot")}) {
        const auto *s=catalog.find(id);
        if(!s || !s->airborne) { std::fprintf(stderr,"Floating species grounded: %s\n",qPrintable(id));return false; }
    }
    double cerberusHeight=0.,thorHeight=0.;
    for(const QString &id:{QStringLiteral("Cerberus"),QStringLiteral("Thor"),QStringLiteral("BaalAvatar"),QStringLiteral("Dionysus")}) {
        const auto *s=catalog.find(id);
        if(!s)return false;
        OverlayWidget w;
        w.setModelPath(s->model,s->isStatic(),s->pitch,s->yaw,s->clipPath,s->renderSize,
            s->viewportScale,s->animationClips,s->size,s->targetHeightPx);
        w.setVisualSettings(s->visual);
        w.setSpriteDefinitions(s->spriteActions,s->moveAnimations);
        w.setWanderPose({},false,false,false);
        w.setBattleFacing(true,true);
        w.setProperty("previewPoseTimeMs",1600);
        w.setProperty("previewTimeMs",600);
        w.setEffects(false);
        w.show();
        const auto capture=[&] {
            QImage frame;
            for(int n=0;n<3;++n){QApplication::processEvents();frame=w.grabFramebuffer();}
            return frame;
        };
        capture();
        if(!w.rendererReady() || !w.targetHeightReady())return false;
        if(auto *screen=w.screen())w.move(screen->availableGeometry().center()-w.rect().center());
        capture();
        const auto ground=w.summonGroundBounds();
        const auto groundCenter=ground.center()+QPointF(w.mapToGlobal(QPoint()));
        if(!ground.isValid() || ground.width()+1.<w.effectiveReferenceHeight()*.85 || ground.width()>std::max(32.,w.effectiveReferenceHeight()*1.25*1.45)+1.) {
            std::fprintf(stderr,"Non-proportional lightning footprint: %s\n",qPrintable(id));return false;
        }
        QRectF previous;
        for(int ms:{1100,1400,1590,1600,1650}) {
            w.setProperty("previewTimeMs",ms);
            const auto frame=capture();
            const auto pixels=modelAlphaBounds(frame);
            const auto dpr=w.devicePixelRatioF();
            const QRectF body(QPointF(pixels.x()/dpr,pixels.y()/dpr),QSizeF(pixels.width()/dpr,pixels.height()/dpr));
            if(body.isEmpty())return false;
            const QRectF global=body.translated(w.mapToGlobal(QPoint()));
            if(previous.isValid() && (std::abs(previous.bottom()-global.bottom())>5. ||
               std::abs(previous.center().x()-global.center().x())>5.)) {
                std::fprintf(stderr,"Summon position jumps: %s at %d ms\n",qPrintable(id),ms);return false;
            }
            previous=global;
        }
        const double expectedX=w.anatomicalFeetForTest() ?
            w.anatomicalFeetForTest()->x()+w.mapToGlobal(QPoint()).x() : previous.center().x();
        if(std::abs(groundCenter.x()-expectedX)>8. || std::abs(groundCenter.y()-previous.bottom())>8.) {
            std::fprintf(stderr,"Ground anchor misses final body anchor: %s\n",qPrintable(id));return false;
        }
        if(id=="Cerberus")cerberusHeight=previous.height();
        if(id=="Thor")thorHeight=previous.height();
        if(id=="BaalAvatar") {
            w.setVitals(s->stats.hp,s->stats.hp,s->stats.mp,s->stats.mp);
            capture();
            const auto feet=w.anatomicalFeetForTest();
            if(!feet || w.vitalsPanelBounds().isEmpty() ||
                std::abs(w.vitalsPanelBounds().center().x()-feet->x())>5.) {
                std::fprintf(stderr,"Baal HP/SP not centered on anatomical feet\n");return false;
            }
        }
    }
    if(cerberusHeight<=0. || thorHeight<=0. || cerberusHeight>=thorHeight) {
        std::fprintf(stderr,"Rendered Cerberus not shorter than Thor\n");return false;
    }
    return true;
}

static bool materialPolicyRegression() {
    QImage image(4,4,QImage::Format_RGBA8888);
    image.fill(QColor(120,40,200,255));
    image.setPixelColor(0,0,QColor(120,40,200,0));
    image.setPixelColor(1,0,QColor(120,40,200,128));
    using dsp::MaterialAlpha;
    const auto opaque=dsp::materialRenderPolicy("OPAQUE",image,false,false,false,.5F,.4F);
    const auto cutout=dsp::materialRenderPolicy("MASK",image,false,false,false,.5F);
    const auto blend=dsp::materialRenderPolicy("BLEND",image,false,false,false,.5F,.4F);
    const auto legacy=dsp::materialRenderPolicy("",image,false,true,false);
    const auto atlas=dsp::materialRenderPolicy("OPAQUE",image,false,true,false);
    if(opaque.alpha!=MaterialAlpha::Opaque || opaque.opacity!=1.F || !opaque.smooth ||
       cutout.alpha!=MaterialAlpha::Cutout || cutout.smooth ||
       blend.alpha!=MaterialAlpha::Blend || blend.opacity!=.4F ||
       legacy.alpha!=MaterialAlpha::Cutout || legacy.smooth || atlas.smooth) return false;
#ifdef Q_OS_WIN
    OverlayWidget w;
    w.setProperty("_dspSharedProducer",true);
    w.setProperty("previewTimeMs",2400);
    w.setProperty("previewPoseTimeMs",2400);
    w.setModelPath("model.DAE");
    w.setEffects(false);
    w.show();
    QElapsedTimer timer;timer.start();
    while(!w.rendererReady() && timer.elapsed()<5000) {QApplication::processEvents();QThread::msleep(10);}
    for(int i=0;i<8;++i){QApplication::processEvents();w.grabFramebuffer();}
    if(!w.rendererReady() || w.property("_dspModelDepthBits").toInt()<16 || w.sharedCompletedFrame().isNull()) {
        std::fprintf(stderr,"Shared renderer lacks depth-backed completed frame\n");return false;
    }
#endif
    return true;
}
#include "SharedDesktopSurface.h"

static int sharedDragStability() {
    for (const QString &path : {QStringLiteral("model.DAE"),
                                QStringLiteral("models/Doom/Imp/idle.png")}) {
        auto fail=[&](int code,const char *reason) {
            std::fprintf(stderr,"Shared drag %s: %s (code %d)\n",qPrintable(path),reason,code);
            return code;
        };
        OverlayWidget widget;
        widget.setProperty("_dspSharedProducer",true);
        widget.setWindowOpacity(0.);
        widget.setModelPath(path);
        widget.setEffects(false);
        widget.setProperty("previewTimeMs",2400);
        widget.show();
        const QPoint initial=QGuiApplication::primaryScreen()->availableGeometry().center()-QPoint(140,140);
        widget.setDesktopPosition(initial);
        dsp::SharedDesktopSurface surface;
        QMap<QString,OverlayWidget*> sources{{"drag",&widget}};
        QElapsedTimer timer;
        timer.start();
        while(timer.elapsed()<3000) {
            QApplication::processEvents();
            surface.refresh(sources);
            if(widget.summonFinished() && widget.rendererReady() && !widget.sharedCompletedFrame().isNull() &&
               !widget.visualShape().isEmpty()) break;
            QThread::msleep(10);
        }
        if(!widget.summonFinished() || !widget.rendererReady() || widget.sharedCompletedFrame().isNull() || widget.visualShape().isEmpty()) return fail(1,"renderer or summon not ready");
        // Allow the native surface and its input region to settle before capture.
        for(int n=0;n<5;++n) {
            QApplication::processEvents();
            widget.grabFramebuffer();
            surface.refresh(sources);
            QThread::msleep(20);
        }
        QApplication::processEvents();
        surface.refresh(sources);
        const auto shape=widget.visualShape();
        if(shape.isEmpty()) return fail(10,"empty settled input shape");
        const auto widest=std::max_element(shape.begin(),shape.end(),[](const QRect &a,const QRect &b){return a.width()<b.width();});
        const QPoint start=widget.sharedFrameOrigin()+widest->center();
        auto send=[&](QEvent::Type type,QPoint global) {
            QMouseEvent event(type,QPointF(surface.mapFromGlobal(global)),QPointF(global),
                type==QEvent::MouseMove ? Qt::NoButton : Qt::LeftButton,
                type==QEvent::MouseButtonRelease ? Qt::NoButton : Qt::LeftButton,Qt::NoModifier);
            QApplication::sendEvent(&surface,&event);
        };
        QPoint logical=initial;
        widget.onMoved=[&](QPoint p){logical=p+widget.canvasOriginOffset();};
        send(QEvent::MouseButtonPress,start);
        if(!widget.isDragging()) {
            std::fprintf(stderr,"press global=(%d,%d) surface=(%d,%d) frame=(%d,%d) summon=%d\\n",start.x(),start.y(),surface.geometry().x(),surface.geometry().y(),widget.sharedFrameOrigin().x(),widget.sharedFrameOrigin().y(),int(widget.summonFinished()));
            return fail(2,"mouse press did not acquire drag");
        }
        const QPoint cursor=start+QPoint(30,-30);
        send(QEvent::MouseMove,cursor);
        const QPoint held=logical;
        if(held==initial) return fail(3,"mouse move did not change position");
        QApplication::processEvents();
        surface.refresh(sources);
        const QRect sampleArea=shape.boundingRect().translated(surface.mapFromGlobal(start+held-initial-widest->center())).intersected(surface.rect());
        const QImage heldPixels=surface.grab(sampleArea).toImage();
        if(heldPixels.isNull() || alphaBounds(heldPixels).isEmpty()) return fail(8,"missing captured pixels");
        for(int i=0;i<20;++i) {
            // A stale simulation tick must not replace the captured position.
            const QPoint before=widget.sharedFrameLogicalOrigin();
            widget.setDesktopPosition(held+QPoint(0,80));
            if(widget.sharedFrameLogicalOrigin()!=before) return fail(6,"simulation overwrote captured position");
            if(i==5) {
                QJsonObject visual;
                visual["canvasPadding"]=512;
                widget.setVisualSettings(visual);
            }
            send(QEvent::MouseMove,cursor);
            if(logical!=held || widget.sharedFrameLogicalOrigin()!=held) {
                std::fprintf(stderr,"Shared drag jumped: %s tick %d expected=(%d,%d) callback=(%d,%d) frame=(%d,%d)\n",qPrintable(path),i,held.x(),held.y(),logical.x(),logical.y(),widget.sharedFrameLogicalOrigin().x(),widget.sharedFrameLogicalOrigin().y());
                return 4;
            }
            QApplication::processEvents();
            surface.refresh(sources);
            if(widget.sharedFrameLogicalOrigin()!=held) return fail(7,"completed frame moved logical anchor");
            if(surface.grab(sampleArea).toImage()!=heldPixels) return fail(9,"captured pixels changed with stationary mouse");
        }
        send(QEvent::MouseButtonRelease,cursor);
        if(widget.isDragging()) return fail(5,"mouse release did not end drag");
    }
    return 0;
}

static int sharedFrames() {
    OverlayWidget widget;
    widget.setProperty("_dspSharedProducer",true);
    widget.setWindowOpacity(0.);
    widget.setModelPath("model.DAE");
    widget.move(80,80);
    widget.show();
    dsp::SharedDesktopSurface surface;
    OverlayWidget other;
    other.setProperty("_dspSharedProducer",true);
    other.setWindowOpacity(0.);
    other.setModelPath("model.DAE");
    other.move(400,80);
    other.show();
    QMap<QString,OverlayWidget*> sources{{"model",&widget},{"other",&other}};
    QElapsedTimer timer;
    timer.start();
    qint64 key=0, last=0, gap=0;
    int frames=0, empty=0;
    while(timer.elapsed()<7000) {
        QApplication::processEvents();
        const auto &image=widget.sharedCompletedFrame();
        if(image.cacheKey()!=key) {
            key=image.cacheKey();
            surface.refresh(sources);
            const auto now=timer.elapsed();
            if(now>=2000) {
                if(last) gap=qMax(gap,now-last);
                last=now;
                ++frames;
                if(widget.visualShape().isEmpty()) ++empty;
            }
        }
        QThread::msleep(1);
    }
    std::fprintf(stderr,"shared frames=%d fps=%.2f empty=%d maxGap=%lld ms\n",
                 frames,frames*1000./(timer.elapsed()-2000),empty,(long long)gap);
    if(frames<2 || empty || !widget.rendererReady() ||
       widget.property("_dspModelDepthBits").toInt()<16) return 1;
    widget.showBattleEffect("fire", "agi");
    other.showBattleEffect("ice", "bufu");
    QElapsedTimer effectTimer;
    effectTimer.start();
    bool effectPresented=false;
    while(effectTimer.elapsed()<1000 && !effectPresented) {
        QApplication::processEvents();
        surface.refresh(sources);
        effectPresented=widget.battleEffectBoundsForTest().isValid() &&
                        other.battleEffectBoundsForTest().isValid() &&
                        !widget.sharedCompletedFrame().isNull() &&
                        !other.sharedCompletedFrame().isNull();
        QThread::msleep(5);
    }
    if(!effectPresented) {
        std::fprintf(stderr,"Attack effect did not reach the shared frame\n");
        return 7;
    }
    const QPoint marker=surface.mapFromGlobal(widget.sharedFrameOrigin()+widget.visualShape().boundingRect().center());
    surface.setExternalPainter([marker](QPainter &p, QPoint) { p.fillRect(QRect(marker-QPoint(3,3),QSize(7,7)),Qt::red); },QRegion(QRect(marker-QPoint(4,4),QSize(9,9))));
    QApplication::processEvents();
    const auto painted=surface.grab(QRect(marker,QSize(1,1))).toImage();
    if(painted.isNull() || painted.pixelColor(0,0).red()<200) return 8;
    surface.setExternalPainter({});
    const auto shape=widget.visualShape();
    if(shape.isEmpty()) return 2;
    const QPoint origin=widget.sharedFrameOrigin();
    const QPoint start=origin+shape.begin()->center();
    auto send=[&](QEvent::Type type,QPoint global) {
        QMouseEvent event(type,QPointF(surface.mapFromGlobal(global)),QPointF(global),
            type==QEvent::MouseMove ? Qt::NoButton : Qt::LeftButton,
            type==QEvent::MouseButtonRelease ? Qt::NoButton : Qt::LeftButton,Qt::NoModifier);
        QApplication::sendEvent(&surface,&event);
    };
    send(QEvent::MouseButtonPress,start);
    if(!widget.isDragging() || QWidget::mouseGrabber()!=&surface) return 3;
    for(int i=1;i<=40;++i) {
        if(i%10==0) widget.setBattleFacing(i%20==0,true);
        if(i==16) widget.setFixedSize(widget.size()+QSize(32,32));
        send(QEvent::MouseMove,start+QPoint(20+i*2,30));
        QApplication::processEvents();
        surface.refresh(sources);
        const auto hit=widget.visualShape();
        if(hit.isEmpty() || !widget.isDragging()) return 4;
        const auto &frame=widget.sharedCompletedFrame();
        const auto widest=std::max_element(hit.begin(),hit.end(),
            [](const QRect &a,const QRect &b){ return a.width()<b.width(); });
        const QPoint local=widest->center();
        const QPoint pixel=local*frame.devicePixelRatio();
        if(!frame.valid(pixel) || frame.pixelColor(pixel).alpha()<=2) return 5;
        const QPoint point=surface.mapFromGlobal(widget.sharedFrameOrigin()+local);
        const auto sample=surface.grab(QRect(point,QSize(1,1))).toImage();
        if(sample.isNull() || sample.pixelColor(0,0).alpha()<=2) return 6;
        QThread::msleep(8);
    }
    send(QEvent::MouseButtonRelease,start+QPoint(100,30));
    if (widget.isDragging() || QWidget::mouseGrabber()==&surface || widget.sharedFrameOrigin()==origin)
        return 1;
    surface.setExternalPainter([marker](QPainter &p,QPoint) {
        p.fillRect(QRect(marker-QPoint(3,3),QSize(7,7)),Qt::red);
    },QRegion(QRect(marker-QPoint(4,4),QSize(9,9))));
    surface.refresh({});
    if (!surface.isVisible()) return 9;
    surface.setExternalPainter({});
    if (surface.isVisible()) return 10;
    return 0;
}

static bool summonFadeRegression() {
    for (const QString &path : {QStringLiteral("models/Doom/Imp/idle.png"),QStringLiteral("model.DAE")}) {
        OverlayWidget widget;
        widget.setEffects(false);
        widget.setModelPath(path);
        widget.setProperty("previewPoseTimeMs",1600);
        widget.setProperty("previewTimeMs",300);
        widget.show();
        const auto capture=[&](int ms) {
            widget.setProperty("previewTimeMs",ms);
            QImage image;
            for(int n=0;n<6;++n) { QApplication::processEvents(); image=widget.grabFramebuffer(); }
            return image.convertToFormat(QImage::Format_ARGB32);
        };
        const auto early=capture(300), black=capture(800), middle=capture(1300), color=capture(1700);
        if (early.isNull() || black.isNull() || middle.isNull() || color.isNull()) return false;
        auto stats=[](const QImage &image) {
            qint64 alpha=0, colored=0;
            for(int y=0;y<image.height();++y) {
                const auto *row=reinterpret_cast<const QRgb *>(image.constScanLine(y));
                for(int x=0;x<image.width();++x) if(qAlpha(row[x])>8) {
                    alpha+=qAlpha(row[x]);
                    colored+=qRed(row[x])+qGreen(row[x])+qBlue(row[x]);
                }
            }
            return qMakePair(alpha,colored);
        };
        const auto a=stats(early), b=stats(black), m=stats(middle), c=stats(color);
        if (a.first<=0 || b.first<=a.first || a.second || b.second || m.second<=0 || m.second>=c.second) {
            std::fprintf(stderr,"Summon fade failed for %s: %lld/%lld/%lld colored %lld/%lld/%lld\n",
                         qPrintable(path),a.first,b.first,c.first,a.second,b.second,c.second);
            return false;
        }
        widget.close();
    }
    return true;
}

static bool reviveSkipsSummonRegression() {
    OverlayWidget widget;
    widget.setModelPath(QStringLiteral("models/Doom/Imp/idle.png"));
    widget.setEffects(true);
    widget.showBattleEffect(QStringLiteral("revive"));
    widget.show();
    if (widget.sharedSummonEffectTime() >= 0) {
        std::fprintf(stderr, "Revival still exposes the summon lightning\n");
        return false;
    }
    for (int i = 0; i < 4; ++i) {
        QApplication::processEvents();
        widget.grabFramebuffer();
    }
    if (!widget.battleEffectBoundsForTest().isValid()) {
        std::fprintf(stderr, "Revival effect did not reach the character frame\n");
        return false;
    }
    return true;
}

static bool battleLightningContactFor(const QString &id) {
    const QString filePath=QStringLiteral(JACKFROST_SOURCE_DIR)+"/catalog/characters/"+id+".json";
    QFile file(filePath);
    if(!file.open(QIODevice::ReadOnly)) {
        std::fprintf(stderr,"Cannot read lightning fixture %s\n",qPrintable(filePath));
        return false;
    }
    const auto d=QJsonDocument::fromJson(file.readAll()).object();
    OverlayWidget widget;
    widget.setEffects(true);
    widget.setModelPath(d["model"].toString(),false,float(d["pitch"].toDouble()),
        float(d["yaw"].toDouble()),d["clipPath"].toString(),float(d["renderSize"].toDouble()),
        float(d["viewportScale"].toDouble(1.)),d["animationClips"].toObject(),
        float(d["size"].toDouble(1.)),d["targetHeightPx"].toInt());
    widget.setVisualSettings(d["visual"].toObject());
    widget.setSpriteDefinitions(d["spriteActions"].toObject(),d["moveAnimations"].toObject());
    widget.setBattleFacing(true,true);
    widget.setProperty("previewTimeMs",2400);
    widget.show();
    QElapsedTimer wait;
    wait.start();
    while(!widget.rendererReady() && wait.elapsed()<8000) {
        QApplication::processEvents();
        QThread::msleep(10);
    }
    if(!widget.rendererReady()) {
        std::fprintf(stderr,"Lightning renderer not ready for %s\n",qPrintable(id));
        return false;
    }
    for(int n=0;n<4;++n) { QApplication::processEvents(); widget.grab(); }
    const QImage baseline=widget.grab().toImage().convertToFormat(QImage::Format_ARGB32);
    const auto baselineAlpha=modelAlphaBounds(baseline);
    const auto body=widget.visualShape().intersected(
        QRegion(widget.logicalVisualBounds().translated(widget.canvasOriginOffset())));
    if(body.isEmpty() || baseline.isNull()) return false;
    widget.showBattleEffect(QStringLiteral("elec"),QStringLiteral("zio"));
    QElapsedTimer pulseWait; pulseWait.start();
    while(widget.sharedBoltFlashOpacity()!=210 && pulseWait.elapsed()<1200) {
        QApplication::processEvents(); QThread::msleep(4);
    }
    widget.update(); QApplication::processEvents(); QThread::msleep(20);
    const QImage flashed=widget.grab().toImage().convertToFormat(QImage::Format_ARGB32);
    while(widget.sharedBoltFlashOpacity()==210 && pulseWait.elapsed()<1500) {
        QApplication::processEvents(); QThread::msleep(4);
    }
    widget.update(); QApplication::processEvents(); QThread::msleep(20);
    const QImage pulseOff=widget.grab().toImage().convertToFormat(QImage::Format_ARGB32);
    while(widget.battleEffectInProgress() && pulseWait.elapsed()<2200) {
        QApplication::processEvents(); QThread::msleep(4);
    }
    const QImage restored=widget.grab().toImage().convertToFormat(QImage::Format_ARGB32);
    if(flashed.isNull() || pulseOff.isNull() || restored.isNull()) return false;
    const double dpr=widget.devicePixelRatioF();
    const QRect pxBody=QRectF(body.boundingRect().x()*dpr,body.boundingRect().y()*dpr,
        body.boundingRect().width()*dpr,body.boundingRect().height()*dpr).toAlignedRect();
    const auto meanLuma=[&](const QImage &frame) {
        qint64 total=0,count=0;
        const QRect clipped=pxBody.intersected(frame.rect());
        for(int y=clipped.top();y<=clipped.bottom();++y) for(int x=clipped.left();x<=clipped.right();++x) {
            const QColor c=frame.pixelColor(x,y);
            if(c.alpha()<180) continue;
            total+=c.red()+c.green()+c.blue(); ++count;
        }
        return count ? double(total)/double(count) : 0.;
    };
    const double base=meanLuma(baseline), white=meanLuma(flashed);
    const double off=meanLuma(pulseOff), end=meanLuma(restored);
    if(base<=0. || white<=base+12. || std::abs(end-base)>48.) {
        std::fprintf(stderr,"Lightning contact/restore failed for %s (luma %.1f/%.1f/%.1f/%.1f frame=%dx%d alpha=%d,%d %dx%d body=%d,%d %dx%d dpr=%.2f)\n",
            qPrintable(id),base,white,off,end,baseline.width(),baseline.height(),baselineAlpha.x(),baselineAlpha.y(),baselineAlpha.width(),baselineAlpha.height(),body.boundingRect().x(),body.boundingRect().y(),body.boundingRect().width(),body.boundingRect().height(),dpr);
        return false;
    }
    return true;
}

static bool battleLightningContactRegression() {
    return battleLightningContactFor(QStringLiteral("Pixie")) &&
           battleLightningContactFor(QStringLiteral("Mario"));
}

int main(int argc, char **argv) {
    QSurfaceFormat format;
    format.setVersion(3,3);
    format.setProfile(QSurfaceFormat::CoreProfile);
    format.setAlphaBufferSize(8);
    format.setDepthBufferSize(24);
    QSurfaceFormat::setDefaultFormat(format);
    QApplication app(argc,argv);
    if (app.arguments().contains("--summon-fade")) return summonFadeRegression()?0:1;
    if (app.arguments().contains("--revive-no-summon")) return reviveSkipsSummonRegression()?0:1;
    if (app.arguments().contains("--battle-lightning-contact")) return battleLightningContactRegression()?0:1;
#ifdef DSP_TEST_NATIVE_TRANSFER
    int windowsNativeTransfer();
    if (app.arguments().contains("--native-transfer")) return windowsNativeTransfer();
#endif
    if(app.arguments().contains("--shared-drag-stability")) return sharedDragStability();
    if(app.arguments().contains("--shared-frames")) return sharedFrames();
    app.setQuitOnLastWindowClosed(false);
    if(app.arguments().contains("--material-policy")) return materialPolicyRegression()?0:1;
    if (app.arguments().contains("--summon-anatomy")) return summonAnatomyRegression() ? 0 : 1;
    if (app.arguments().contains("--all-characters")) {
#ifdef Q_OS_WIN
        qunsetenv("DSP_WINDOWS_LAYERED_INDEPENDENT");
#endif
        return allRosterPresentation() ? 0 : 1;
    }
    // Exercise both scheduling modes, including transitions while visible.
    const auto originalCentral = qgetenv("DSP_CENTRAL_RENDER_TICK");
    const bool hadCentral = qEnvironmentVariableIsSet("DSP_CENTRAL_RENDER_TICK");
    const auto originalFps = qgetenv("DSP_RENDER_FPS");
    const bool hadFps = qEnvironmentVariableIsSet("DSP_RENDER_FPS");
    qunsetenv("DSP_RENDER_FPS");
    for (const char *central : {"0", "1"}) {
        qputenv("DSP_CENTRAL_RENDER_TICK", central);
        for (const QString &path : {QStringLiteral("models/Doom/Imp/idle.png"), QStringLiteral("model.DAE")})
            if (!cadenceTest(path)) {
                std::fprintf(stderr, "Per-animation cadence regression: %s, central=%s\n", qPrintable(path), central);
                return 1;
            }
    }
    if (hadCentral) qputenv("DSP_CENTRAL_RENDER_TICK", originalCentral);
    else qunsetenv("DSP_CENTRAL_RENDER_TICK");
    if (hadFps) qputenv("DSP_RENDER_FPS", originalFps);
    else qunsetenv("DSP_RENDER_FPS");
    std::fprintf(stderr, "9.3 per-animation cadence transitions verified\n");
    if (!summonAndMaskTest(QStringLiteral("models/Doom/ArchVile/idle.png"))) {
        std::fprintf(stderr,"Arch-Vile summon alignment or alpha synchronization failed\n"); return 1;
    }
    if (!unlockNoticeTest(QStringLiteral("models/Doom/Imp/idle.png"))) {
        std::fprintf(stderr,"Unlock notice rendering or five-second expiry failed\n"); return 1;
    }
#ifdef Q_OS_WIN
    const bool defaults = app.arguments().contains("--defaults");
    if (defaults || app.arguments().contains("--independent")) {
        if (defaults) {
            const char *names[] = {"DSP_SHARED_DESKTOP", "DSP_WINDOWS_LAYERED_INDEPENDENT",
                "DSP_WINDOWS_INDEPENDENT_PBO", "DSP_RASTER_HUD",
                "DSP_CENTRAL_RENDER_TICK", "DSP_PERF_KEEP_OPEN"};
            for (const auto *name : names) qputenv(name, "0");
            dsp::applyWindowsRenderDefaults();
            for (const auto *name : names)
                if (qgetenv(name) != "0") return 1;
            for (const auto *name : names) qunsetenv(name);
            dsp::applyWindowsRenderDefaults();
            for (const auto *name : names)
                if (qgetenv(name) != "1") return 1;
            std::fprintf(stderr, "Windows production defaults and explicit opt-outs verified\n");
        } else {
            qputenv("DSP_WINDOWS_LAYERED_INDEPENDENT", "1");
        }
        std::fprintf(stderr, "WIN-02.5d native regression: begin\n");
        if (!nativeSurfaceTest()) { std::fprintf(stderr, "Native surface test failed\n"); return 1; }
        for (const QString &path : {QStringLiteral("models/Doom/Imp/idle.png"), QStringLiteral("model.DAE")}) {
            if (!independentRender(path)) { std::fprintf(stderr, "Independent rendering failed: %s\n", qPrintable(path)); return 1; }
        }
        std::fprintf(stderr, "WIN-02.5d native regression: both renderers verified\n");
        return 0;
    }
    qunsetenv("DSP_WINDOWS_LAYERED_INDEPENDENT");
#endif
    for (const QString &path : {QStringLiteral("models/Doom/Imp/idle.png"),QStringLiteral("model.DAE")})
        if (!characterSizePresentation(path)) return 1;
    if (!actualNocturnePresentation()) return 1;
#ifdef Q_OS_LINUX
    if (!mixedFrameStability()) {
        std::fprintf(stderr,"Mixed 2D/3D complete-frame stability failed\n");
        return 1;
    }
#endif
    for (const QString &path : {QStringLiteral("models/Doom/Imp/idle.png"), QStringLiteral("model.DAE")}) {
        if (!render(path)) { std::fprintf(stderr,"Rendering failed: %s\n",qPrintable(path)); return 1; }
    }
    return 0;
}
