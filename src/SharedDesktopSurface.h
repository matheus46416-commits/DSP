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
#include "OverlayWidget.h"

namespace dsp {
// Experimental compositor: existing model renderers are retained as frame
// producers. Only this surface presents character pixels to the desktop.
class SharedDesktopSurface final : public QWidget {
public:
    struct Layer { QPointer<OverlayWidget> source; QPoint origin; QImage image; QRegion hit; };
    explicit SharedDesktopSurface() : QWidget(nullptr, Qt::Tool | Qt::FramelessWindowHint |
            Qt::WindowStaysOnTopHint | Qt::WindowDoesNotAcceptFocus) {
        setAttribute(Qt::WA_TranslucentBackground);
        setAttribute(Qt::WA_ShowWithoutActivating);
        setMouseTracking(true);
#ifndef Q_OS_WIN
        setMask(QRegion(QRect(-1,-1,1,1)));
#endif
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
            if(it==next.cend() || it->origin!=l.origin || it->image.cacheKey()!=l.image.cacheKey() || it->hit!=l.hit)
                dirty|=l.hit.boundingRect().translated(l.origin).adjusted(-2,-2,2,2);
        }
        for(const auto &l:next) {
            auto it=std::find_if(old.cbegin(),old.cend(),[&](const Layer &n){return n.source==l.source;});
            if(it==old.cend() || it->origin!=l.origin || it->image.cacheKey()!=l.image.cacheKey() || it->hit!=l.hit)
                dirty|=l.hit.boundingRect().translated(l.origin).adjusted(-2,-2,2,2);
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
        if (geometry()!=desktop) setGeometry(desktop);
        QVector<Layer> next;
        for (auto* source:sources) {
            if (!source || !source->isVisible()) continue;
            QImage frame=source->sharedCompletedFrame();
            if (frame.isNull() || !source->rendererReady()) continue;
            next.push_back({source,source->sharedFrameOrigin()-desktop.topLeft(),
                            std::move(frame),source->visualShape()});
        }
        // Draw the carrier last so its head and arms remain visible.
        std::stable_sort(next.begin(),next.end(),[](const Layer& a,const Layer& b){
            return int(a.source && a.source->endermanHolding)<int(b.source && b.source->endermanHolding);
        });
        const QRegion dirty=changedLayerRegion(layers,next);
        layers=std::move(next);
        QRegion region=combinedRegion(layers).intersected(rect());
        if (region.isEmpty()) region=QRegion(QRect(-1,-1,1,1));
        if (!layers.isEmpty() && !isVisible()) show();
        commitRegion(region);
        if (layers.isEmpty()) hide();
        if(!dirty.isEmpty()) update(dirty);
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
        for (const auto& layer:layers) {
            if(layer.source && layer.source->carriedBy && !layer.source->carriedBy->carryRearFrame().isNull() && !layer.source->carriedBy->carryFrontFrame().isNull()) continue;
            if(layer.source && layer.source->endermanHolding && !layer.source->carryRearFrame().isNull() && !layer.source->carryFrontFrame().isNull()) {
                painter.drawImage(layer.origin,layer.source->carryRearFrame());
                for(const auto& passenger:layers)
                    if(passenger.source && passenger.source->carriedBy.data()==layer.source.data()) painter.drawImage(passenger.origin,passenger.image);
                painter.drawImage(layer.origin,layer.source->carryFrontFrame());
            } else painter.drawImage(layer.origin,layer.image);
        }
    }
    void mousePressEvent(QMouseEvent* e) override {
        int i=hitLayer(layers,e->position().toPoint());
        captured=i>=0?layers[i].source:QPointer<OverlayWidget>();
        forward(e,captured);
        if(captured && captured->isDragging()) grabMouse();
    }
    void mouseMoveEvent(QMouseEvent* e) override {
        auto target=captured;
        if (!target) { int i=hitLayer(layers,e->position().toPoint()); if(i>=0)target=layers[i].source; }
        forward(e,target);
        if(captured && captured->isDragging()) {
            QRegion dirty;
            for(auto &layer:layers) if(layer.source==captured) {
                dirty|=layer.hit.boundingRect().translated(layer.origin).adjusted(-2,-2,2,2);
                layer.origin=captured->sharedFrameOrigin()-geometry().topLeft();
                dirty|=layer.hit.boundingRect().translated(layer.origin).adjusted(-2,-2,2,2);
            }
            commitRegion(combinedRegion(layers).intersected(rect()));
            if(!dirty.isEmpty()) update(dirty);
        }
    }
    void mouseReleaseEvent(QMouseEvent* e) override {
        forward(e,captured); captured.clear();
        if(QWidget::mouseGrabber()==this) releaseMouse();
        commitRegion(combinedRegion(layers).intersected(rect())); update();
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
    void commitRegion(QRegion region) {
        if(region.isEmpty()) region=QRegion(QRect(-1,-1,1,1));
#ifdef Q_OS_WIN
        // Expanding rather than replacing the native clipping region during
        // capture avoids clipping the previously committed backing-store frame.
        // Windows layered windows already pass through zero-alpha pixels.
        // Do not change the native clipping region during presentation.
        nativeInput=region;
        return;
#endif
        applyInputRegion(region);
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
    QPointer<OverlayWidget> captured;
    void forward(QMouseEvent* e,QPointer<OverlayWidget> target) {
        if (!target) return;
        QPoint local=target->mapFromGlobal(e->globalPosition().toPoint());
        for(const auto &layer:layers) if(layer.source==target) {local=e->globalPosition().toPoint()-geometry().topLeft()-layer.origin;break;}
        QMouseEvent event(e->type(),QPointF(local),
                          e->globalPosition(),e->button(),e->buttons(),e->modifiers());
        QApplication::sendEvent(target,&event);
        e->accept();
    }
};
}
