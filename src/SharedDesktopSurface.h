#pragma once
#include <QWidget>
#include <QPainter>
#include <QImage>
#include <QRegion>
#include <QVector>
#include <QPointer>
#include <QMouseEvent>
#include <QContextMenuEvent>
#include <QApplication>
#include <QScreen>
#include <QGuiApplication>
#include <QTimer>
#include <QMap>
#include <QLibrary>
#include <vector>
#include <algorithm>
#include <optional>
#include <QDebug>
#include <QCursor>
#include "OverlayWidget.h"
#include "DesktopVisibility.h"
#include "Encounter.h"
#include "BattleStrike.h"

namespace dsp {
// Experimental compositor: existing model renderers are retained as frame
// producers. Only this surface presents character pixels to the desktop.
class SharedDesktopSurface final : public QWidget {
public:
    struct Layer {
        QPointer<OverlayWidget> source; QPoint origin; QImage image; QRegion hit;
        QRect effectArea;
        QRegion flashMask;
        QRectF ground;
        QPointF boltTarget;
        int summonMs=-1, boltMs=-1, boltStrikes=0;
        int boltFlashOpacity=0;
        QRect vitals;
    };
    explicit SharedDesktopSurface() : QWidget(nullptr, Qt::Tool | Qt::FramelessWindowHint |
            Qt::WindowStaysOnTopHint | Qt::WindowDoesNotAcceptFocus) {
        setAttribute(Qt::WA_TranslucentBackground);
        setAttribute(Qt::WA_ShowWithoutActivating);
        setMouseTracking(true);
        setWindowTitle(QStringLiteral("DSP - shared desktop renderer"));
#ifndef Q_OS_WIN
        setMask(QRegion(QRect(-1,-1,1,1)));
#endif
    }
    void setExternalPainter(std::function<void(QPainter &, QPoint)> painter, QRegion area = {}) {
        const QRegion dirty = externalArea.united(area);
        externalPainter = std::move(painter);
        externalArea = std::move(area);
        if (externalPainter) ensureDesktopWindowVisible(*this,true);
        if (!externalPainter && layers.isEmpty()) ensureDesktopWindowVisible(*this,false);
        if (!dirty.isEmpty()) update(dirty);
    }
    bool presents(const OverlayWidget *source) const {
        return isVisible() && !isMinimized() &&
            std::any_of(layers.cbegin(),layers.cend(),[&](const Layer &layer) {
                return layer.source==source && !layer.image.isNull() && !layer.hit.isEmpty();
            });
    }
    static int hitLayer(const QVector<Layer>& layers, QPoint point) {
        for (int i=layers.size()-1;i>=0;--i)
            if (layers[i].hit.contains(point-layers[i].origin)) return i;
        return -1;
    }
    static QRegion dragPresentationRegion(const QRegion &previous,const QRegion &next,bool dragging) {
        return dragging ? previous.united(next) : next;
    }
    static QRegion changedLayerRegion(const QVector<Layer> &old,const QVector<Layer> &next) {
        QRegion dirty;
        for(const auto &l:old) {
            auto it=std::find_if(next.cbegin(),next.cend(),[&](const Layer &n){return n.source==l.source;});
            if(it==next.cend() || it->origin!=l.origin || it->image.cacheKey()!=l.image.cacheKey() || it->hit!=l.hit || it->summonMs!=l.summonMs || it->boltMs!=l.boltMs || it->boltFlashOpacity!=l.boltFlashOpacity) {
                dirty|=l.hit.boundingRect().translated(l.origin).adjusted(-2,-2,2,2);
                dirty|=l.effectArea;
            }
        }
        for(const auto &l:next) {
            auto it=std::find_if(old.cbegin(),old.cend(),[&](const Layer &n){return n.source==l.source;});
            if(it==old.cend() || it->origin!=l.origin || it->image.cacheKey()!=l.image.cacheKey() || it->hit!=l.hit || it->summonMs!=l.summonMs || it->boltMs!=l.boltMs || it->boltFlashOpacity!=l.boltFlashOpacity) {
                dirty|=l.hit.boundingRect().translated(l.origin).adjusted(-2,-2,2,2);
                dirty|=l.effectArea;
            }
        }
        return dirty;
    }
    static QRegion combinedRegion(const QVector<Layer>& layers) {
        QRegion result;
        for (const auto& layer:layers) result |= layer.hit.translated(layer.origin);
        return result;
    }
    void refresh(const QMap<QString,OverlayWidget*>& sources) {
        QRect desktop;
        for (auto* screen:QGuiApplication::screens()) desktop=desktop.united(screen->geometry());
        if (!desktop.isValid()) return;
        // Restore the one real presentation surface before calculating
        // native origins; restoring a minimized window may change geometry.
        const bool wanted=externalPainter || std::any_of(sources.cbegin(),sources.cend(),
            [](const OverlayWidget *source) {
                return source && source->isVisible() && !source->isMinimized() &&
                    source->rendererReady() && !source->sharedCompletedFrame().isNull();
            });
        const bool restored=wanted && ensureDesktopWindowVisible(*this,true);
        if (requestedDesktop != desktop || restored) {
            requestedDesktop=desktop;
            setGeometry(desktop);
        }
        // Use the actual surface origin, not the requested screen rectangle.
        // X11 window managers may offset a tool window from that rectangle.
        const QPoint surfaceOrigin=mapToGlobal(QPoint(0,0));
        QVector<Layer> next;
        for (auto* source:sources) {
            if (!source || !source->isVisible() || source->isMinimized()) continue;
            QImage frame=source->sharedCompletedFrame();
            if (frame.isNull() || !source->rendererReady()) continue;
            Layer layer{source,source->sharedRawFrameOrigin()-surfaceOrigin,
                        std::move(frame),source->visualShape()};
            layer.vitals=source->sharedFrameVitalsPanel();
            // During capture keep the exact presented bitmap and its canvas anchor.
            // Producer animation, HUD layout and native window movement must not
            // change the grabbed silhouette underneath a stationary pointer.
            if (captured==source && source->isDragging() && dragFrame) {
                layer.image=dragFrame->image;
                layer.hit=dragFrame->hit;
                layer.vitals=dragFrame->vitals;
                layer.origin=source->sharedFrameLogicalOrigin()-dragFrameOffset-surfaceOrigin;
                if (qEnvironmentVariableIntValue("DSP_DRAG_TRACE")) qInfo() << "DRAG refresh" << QCursor::pos() << source->sharedFrameLogicalOrigin() << layer.origin << layer.hit.boundingRect().translated(layer.origin);
            }
            layer.origin=source->capSharedOrigin(layer.origin+surfaceOrigin,layer.vitals)-surfaceOrigin;
            layer.summonMs=source->sharedSummonEffectTime();
            layer.boltMs=source->sharedBoltEffectTime();
            layer.boltStrikes=source->sharedBoltStrikes();
            layer.boltFlashOpacity=source->sharedBoltFlashOpacity();
            layer.flashMask=layer.hit.intersected(QRegion(
                source->logicalVisualBounds().translated(source->canvasOriginOffset())));
            layer.ground=source->summonGroundBounds().translated(layer.origin);
            layer.boltTarget=source->logicalVisualBounds().translated(source->canvasOriginOffset()).center()+layer.origin;
            if (layer.summonMs>=0 || layer.boltMs>=0) {
                const auto global=(layer.ground.center()+surfaceOrigin).toPoint();
                const auto *monitor=QGuiApplication::screenAt(global);
                const int top=monitor ? monitor->geometry().top()-surfaceOrigin.y() : 0;
                const int half=qCeil(std::max(36.,layer.ground.width()*.7));
                layer.effectArea=QRect(qFloor(layer.ground.center().x())-half,top,2*half,
                                       qMax(0,qCeil(layer.ground.bottom())-top+4)).intersected(rect());
            }
            next.push_back(std::move(layer));
        }
        // Draw the carrier last so its head and arms remain visible.
        std::stable_sort(next.begin(),next.end(),[](const Layer& a,const Layer& b){
            return int(a.source && a.source->endermanHolding)<int(b.source && b.source->endermanHolding);
        });
        const QRegion dirty=changedLayerRegion(layers,next);
        layers=std::move(next);
        ensureDesktopWindowVisible(*this,!layers.isEmpty() || bool(externalPainter));
        if (restored) {
            // A restored native backing store need not contain the old
            // pixels, even when every producer retained its cached image.
            repaint();
        } else if(!dirty.isEmpty()) {
            // Present the new layer before publishing its native input region.
            repaint(dirty);
        }
        refreshInput();
    }
protected:
    void paintEvent(QPaintEvent*) override {
        QPainter painter(this);
        painter.setCompositionMode(QPainter::CompositionMode_Source);
        painter.fillRect(rect(),Qt::transparent);
        painter.setCompositionMode(QPainter::CompositionMode_SourceOver);
#ifdef Q_OS_WIN
        painter.setRenderHint(QPainter::SmoothPixmapTransform,true);
#endif
        for (const auto &layer:layers) {
            if (layer.effectArea.isEmpty()) continue;
            painter.save();
            painter.setClipRect(layer.effectArea);
            if (layer.summonMs>=0)
                Encounter::paint(painter,layer.ground,layer.summonMs/1000.f,layer.effectArea.top());
            if (layer.boltMs>=0) {
                const auto target=layer.boltTarget;
                painter.translate(0,layer.effectArea.top());
                drawBattleBolt(painter,QPointF(target.x(),target.y()-layer.effectArea.top()),
                               layer.boltMs,layer.boltStrikes);
            }
            painter.restore();
        }
        for (const auto& layer:layers) {
            if(layer.source && layer.source->carriedBy && !layer.source->carriedBy->carryRearFrame().isNull() && !layer.source->carriedBy->carryFrontFrame().isNull()) continue;
            if(layer.source && layer.source->endermanHolding && !layer.source->carryRearFrame().isNull() && !layer.source->carryFrontFrame().isNull()) {
                painter.drawImage(layer.origin,layer.source->carryRearFrame());
                for(const auto& passenger:layers)
                    if(passenger.source && passenger.source->carriedBy.data()==layer.source.data()) painter.drawImage(passenger.origin,passenger.image);
                painter.drawImage(layer.origin,layer.source->carryFrontFrame());
            } else painter.drawImage(layer.origin,layer.image);
            if (layer.boltMs >= 0 && !layer.flashMask.isEmpty())
                drawBattleBoltContact(painter, layer.flashMask, layer.origin, layer.boltTarget,
                                      layer.boltMs, layer.boltStrikes);
        }
        if (externalPainter) externalPainter(painter, mapToGlobal(QPoint(0,0)));
    }
    void mousePressEvent(QMouseEvent* e) override {
        int i=hitLayer(layers,e->position().toPoint());
        captured=i>=0?layers[i].source:QPointer<OverlayWidget>();
        if (qEnvironmentVariableIntValue("DSP_DRAG_TRACE")) qInfo() << "DRAG press received" << e->globalPosition() << "layer" << i;
        forward(e,captured);
        if (qEnvironmentVariableIntValue("DSP_DRAG_TRACE") && (!captured || !captured->isDragging())) qInfo() << "DRAG press rejected" << e->globalPosition();
        if(captured && captured->isDragging()) {
            dragFrame=layers[i];
            dragFrameOffset=captured->sharedFrameLogicalOrigin()-(layers[i].origin+mapToGlobal(QPoint(0,0)));
            grabMouse();
            if (qEnvironmentVariableIntValue("DSP_DRAG_TRACE")) qInfo() << "DRAG press" << e->globalPosition() << captured->sharedFrameLogicalOrigin() << layers[i].origin << dragFrameOffset << (QWidget::mouseGrabber()==this);
        }
    }
    void mouseMoveEvent(QMouseEvent* e) override {
        // Ignore queued native motion while a synthetic or real capture is
        // no longer accompanied by the left button. Hover must not move it.
        if (captured && captured->isDragging() && !(e->buttons() & Qt::LeftButton)) return;
        auto target=captured;
        if (!target) { int i=hitLayer(layers,e->position().toPoint()); if(i>=0)target=layers[i].source; }
        forward(e,target);
        if(captured && captured->isDragging()) {
            QRegion dirty;
            for(auto &layer:layers) if(layer.source==captured) {
                dirty|=layer.hit.boundingRect().translated(layer.origin).adjusted(-2,-2,2,2);
                const QPoint origin=mapToGlobal(QPoint(0,0));
                layer.origin=captured->capSharedOrigin(captured->sharedFrameLogicalOrigin()-dragFrameOffset,layer.vitals)-origin;
                dirty|=layer.hit.boundingRect().translated(layer.origin).adjusted(-2,-2,2,2);
                if (qEnvironmentVariableIntValue("DSP_DRAG_TRACE")) qInfo() << "DRAG move" << e->globalPosition() << QCursor::pos() << captured->sharedFrameLogicalOrigin() << layer.origin << layer.hit.boundingRect().translated(layer.origin) << (QWidget::mouseGrabber()==this);
            }
            if(!dirty.isEmpty()) repaint(dirty);
            refreshInput();
        }
    }
    void mouseReleaseEvent(QMouseEvent* e) override {
        if (qEnvironmentVariableIntValue("DSP_DRAG_TRACE")) qInfo() << "DRAG release" << e->globalPosition();
        forward(e,captured); captured.clear(); dragFrame.reset();
        if(QWidget::mouseGrabber()==this) releaseMouse();
        refreshInput();
#ifndef Q_OS_WIN
        update();
#endif
    }
    void mouseDoubleClickEvent(QMouseEvent* e) override {
        int i=hitLayer(layers,e->position().toPoint());
        captured=i>=0?layers[i].source:QPointer<OverlayWidget>();
        forward(e,captured);
    }
    void contextMenuEvent(QContextMenuEvent* e) override {
        int i=hitLayer(layers,e->pos());
        if(i<0||!layers[i].source) return;
        auto* target=layers[i].source.data();
        QContextMenuEvent event(e->reason(),target->mapFromGlobal(e->globalPos()),e->globalPos(),e->modifiers());
        QApplication::sendEvent(target,&event);
    }
private:
    void refreshInput() {
#ifndef Q_OS_WIN
        QRegion region=combinedRegion(layers).intersected(rect());
        if(region.isEmpty()) region=QRegion(QRect(-1,-1,1,1));
        applyInputRegion(region);
#endif
    }
    void applyInputRegion(const QRegion& region) {
#ifdef Q_OS_LINUX
        if (QGuiApplication::platformName()==QStringLiteral("xcb")) {
            struct NativeRect { short x,y; unsigned short width,height; };
            using Open=void*(*)(const char*);
            using Combine=void(*)(void*,unsigned long,int,int,int,NativeRect*,int,int,int);
            using Flush=int(*)(void*);
            using Query=int(*)(void*,int*,int*);
            static QLibrary x("libX11.so.6"), shape("libXext.so.6");
            static auto open=reinterpret_cast<Open>(x.resolve("XOpenDisplay"));
            static auto combine=reinterpret_cast<Combine>(shape.resolve("XShapeCombineRectangles"));
            static auto flush=reinterpret_cast<Flush>(x.resolve("XFlush"));
            static auto query=reinterpret_cast<Query>(shape.resolve("XShapeQueryExtension"));
            static void* display=open?open(nullptr):nullptr;
            int event=0,error=0;
            if(display && combine && flush && query && query(display,&event,&error)) {
                if (!mask().isEmpty()) { clearMask(); QGuiApplication::sync(); }
                const auto handle=winId();
                if (region==nativeInput && handle==nativeWindow) return;
                std::vector<NativeRect> rectangles;
                const auto dpr=devicePixelRatioF();
                for(const auto& r:region) {
                    const auto p=QRectF(r.x()*dpr,r.y()*dpr,r.width()*dpr,r.height()*dpr).toAlignedRect();
                    rectangles.push_back({short(p.x()),short(p.y()),static_cast<unsigned short>(p.width()),static_cast<unsigned short>(p.height())});
                }
                combine(display,handle,2,0,0,rectangles.data(),int(rectangles.size()),0,0);
                flush(display);
                nativeInput=region; nativeWindow=handle;
                return;
            }
        }
#endif
        if(mask()!=region)setMask(region);
    }
    QRegion nativeInput;
    WId nativeWindow=0;
    QVector<Layer> layers;
    std::function<void(QPainter &, QPoint)> externalPainter;
    QRegion externalArea;
    QPointer<OverlayWidget> captured;
    std::optional<Layer> dragFrame;
    QPoint dragFrameOffset;
    QRect requestedDesktop;
    void forward(QMouseEvent* e,QPointer<OverlayWidget> target) {
        if (!target) return;
        QPoint local=target->mapFromGlobal(e->globalPosition().toPoint());
        for(const auto &layer:layers) if(layer.source==target) {local=e->globalPosition().toPoint()-mapToGlobal(QPoint(0,0))-layer.origin;break;}
        QMouseEvent event(e->type(),QPointF(local),
                          e->globalPosition(),e->button(),e->buttons(),e->modifiers());
        QApplication::sendEvent(target,&event);
        e->accept();
    }
};
}
