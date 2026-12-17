#pragma once
#include "BattleStrike.h"
#include <QElapsedTimer>
#include <QGuiApplication>
#include <QScreen>
#include <QTimer>
#include <QWidget>
#include <functional>

namespace dsp {
// Independent native surface: the demon's OpenGL viewport and alpha mask
// only cover the character, not the space between it and the screen edge.
class DesktopBolt final : public QWidget {
    QElapsedTimer elapsed;
    QTimer ticker;
    std::function<QPoint()> target;
    QPoint end;
    int power;
    void positionBolt() {
        const QPoint hit = target();
        const auto *monitor = QGuiApplication::screenAt(hit);
        const auto screenRect = (monitor ? monitor : parentWidget()->screen())->geometry();
        const auto area = boltArea(screenRect, hit);
        if (geometry() != area)
            setGeometry(area);
        end = hit - area.topLeft();
    }
    void paintEvent(QPaintEvent *) override {
        QPainter painter(this);
        drawBattleBolt(painter, end, int(elapsed.elapsed()), power);
    }

  public:
    static QRect boltArea(QRect monitor, QPoint hit) {
        return QRect(QPoint(hit.x() - 96, monitor.top()), QPoint(hit.x() + 96, hit.y() + 96))
            .intersected(monitor);
    }
    DesktopBolt(QWidget *owner, int count, std::function<QPoint()> anchor)
        : QWidget(owner, Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint |
                             Qt::WindowTransparentForInput | Qt::WindowDoesNotAcceptFocus |
                             Qt::NoDropShadowWindowHint),
          target(std::move(anchor)), power(count) {
        setAttribute(Qt::WA_TranslucentBackground);
        setAttribute(Qt::WA_ShowWithoutActivating);
        setAttribute(Qt::WA_DeleteOnClose);
        setAttribute(Qt::WA_QuitOnClose, false);
        positionBolt();
        elapsed.start();
        connect(&ticker, &QTimer::timeout, this, [this] {
            if (elapsed.elapsed() >= 360 + 150 * (power - 1) || !parentWidget()->isVisible()) {
                ticker.stop();
                close();
                return;
            }
            positionBolt();
            update();
        });
        ticker.setTimerType(Qt::PreciseTimer);
        ticker.start(16);
        show();
    }
};
} // namespace dsp
