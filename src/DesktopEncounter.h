#pragma once
#include "Encounter.h"
#include <QEvent>
#include <QGuiApplication>
#include <QScreen>
#include <QWidget>

namespace dsp {
// Only the part above the OpenGL canvas lives in this input-transparent window.
class DesktopEncounter final : public QWidget {
    QRectF ground;
    float time = 0;
    bool eventFilter(QObject *object, QEvent *event) override {
        if (object == parentWidget() && event->type() == QEvent::Hide)
            hide();
        return false;
    }
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        Encounter::paint(p, ground, time);
    }

  public:
    explicit DesktopEncounter(QWidget *owner)
        : QWidget(owner, Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint |
                             Qt::WindowTransparentForInput | Qt::WindowDoesNotAcceptFocus |
                             Qt::NoDropShadowWindowHint) {
        owner->installEventFilter(this);
        setAttribute(Qt::WA_TranslucentBackground);
        setAttribute(Qt::WA_ShowWithoutActivating);
        setAttribute(Qt::WA_QuitOnClose, false);
    }
    static QRect area(QRect monitor, QPoint origin, QRectF localGround) {
        const auto feet = localGround.center() + origin;
        const int half = qCeil(localGround.width() * .64) + 1;
        return QRect(qFloor(feet.x()) - half, monitor.top(), 2 * half,
                     qMax(0, origin.y() - monitor.top()))
            .intersected(monitor);
    }
    void present(QRect bounds, QRectF globalGround, float seconds) {
        if (bounds.isEmpty() || !parentWidget()->isVisible()) {
            hide();
            return;
        }
        time = seconds;
        ground = globalGround.translated(-bounds.topLeft());
        if (geometry() != bounds)
            setGeometry(bounds);
        if (!isVisible())
            show();
        update();
    }
};
} // namespace dsp
