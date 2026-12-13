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
        setMask(QRegion(QRect(-1,-1,1,1)));
    }
    static int hitLayer(const QVector<Layer>& layers, QPoint point) {
        for (int i=layers.size()-1;i>=0;--i)
            if (layers[i].hit.contains(point-layers[i].origin)) return i;
        return -1;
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
            if (!source || !source->isVisible() || !source->rendererReady()) continue;
            QImage frame=source->grabFramebuffer();
            if (frame.isNull()) continue;
            next.push_back({source,source->mapToGlobal(QPoint())-desktop.topLeft(),
                            std::move(frame),source->visualShape()});
        }
        layers=std::move(next);
        QRegion region=combinedRegion(layers).intersected(rect());
        if (region.isEmpty()) region=QRegion(QRect(-1,-1,1,1));
        if (mask()!=region) setMask(region);
        if (!layers.isEmpty() && !isVisible()) show();
        if (layers.isEmpty()) hide();
        update();
    }
protected:
    void paintEvent(QPaintEvent*) override {
        QPainter painter(this);
        painter.setCompositionMode(QPainter::CompositionMode_Source);
        painter.fillRect(rect(),Qt::transparent);
        painter.setCompositionMode(QPainter::CompositionMode_SourceOver);
        for (const auto& layer:layers) painter.drawImage(layer.origin,layer.image);
    }
    void mousePressEvent(QMouseEvent* e) override {
        int i=hitLayer(layers,e->position().toPoint());
        captured=i>=0?layers[i].source:QPointer<OverlayWidget>();
        forward(e,captured);
    }
    void mouseMoveEvent(QMouseEvent* e) override {
        auto target=captured;
        if (!target) { int i=hitLayer(layers,e->position().toPoint()); if(i>=0)target=layers[i].source; }
        forward(e,target);
    }
    void mouseReleaseEvent(QMouseEvent* e) override { forward(e,captured); captured.clear(); }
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
    QVector<Layer> layers;
    QPointer<OverlayWidget> captured;
    void forward(QMouseEvent* e,QPointer<OverlayWidget> target) {
        if (!target) return;
        QMouseEvent event(e->type(),QPointF(target->mapFromGlobal(e->globalPosition().toPoint())),
                          e->globalPosition(),e->button(),e->buttons(),e->modifiers());
        QApplication::sendEvent(target,&event);
        e->accept();
    }
};
}
