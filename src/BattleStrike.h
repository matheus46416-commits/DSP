#pragma once
#include <QPainter>
#include <QRadialGradient>
#include <algorithm>
#include <cmath>

namespace dsp {
inline QString fallbackStrike(const QString &element) {
    if (element == "almighty" || element == "almigth")
        return "megido";
    if (element == "impact" || element == "physical")
        return "physical";
    if (element == "elec")
        return "zio";
    return {};
}

inline void drawBattleBolt(QPainter &p, QPointF target, int ms, int power) {
    if (ms < 0 || target.y() <= 0)
        return;
    p.save();
    p.setRenderHint(QPainter::Antialiasing);
    const double width = std::clamp(target.y() * .09, 5., 24.);
    for (int strike = 0; strike < power; strike++) {
        int age = ms - 150 * strike;
        if (age < 0 || age >= 360)
            continue;
        const double fraction = std::min(1., age / 100.);
        const double opacity = std::min(1., (360 - age) / 190.);
        p.setOpacity(opacity);
        QPolygonF bolt;
        const int phase = std::max(0, age - 100) / 52;
        auto point = [&](int j) {
            double dx = width * std::sin(3.9 * j + strike * 4.4 + phase * 7.1) *
                        std::sin(j * 3.14159265 / 18);
            return QPointF(target.x() + dx, target.y() * j / 18.);
        };
        for (int j = 0; j < 18 && j <= 18 * fraction; ++j) {
            auto a = point(j);
            bolt << a;
            if (j + 1 >= 18 * fraction) {
                bolt << a + (point(j + 1) - a) * (18 * fraction - j);
                break;
            }
        }
        auto line = [&](const QPolygonF &points, double scale) {
            for (int k = 0; k < 3; k++) {
                QColor color[] = {QColor(255, 165, 15, 65), QColor(255, 221, 70, 200),
                                  QColor(255, 255, 240)};
                double weight[] = {13, 5, 1.8};
                p.setPen(
                    QPen(color[k], weight[k] * scale, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
                p.drawPolyline(points);
            }
        };
        for (int j : {5, 10, 13})
            if (j + 3 <= fraction * 18) {
                auto base = point(j);
                double x = (j == 10 ? -1 : 1) * width;
                line({base, base + QPointF(x, .07 * target.y()),
                      base + QPointF(.7 * x, .09 * target.y()),
                      base + QPointF(1.6 * x, .15 * target.y())},
                     .45);
            }
        line(bolt, 1);
        if (age >= 100) {
            double radius = width * (1.5 + 2.2 * std::exp(-(age - 100) / 80.));
            QRadialGradient glow(target, radius);
            glow.setColorAt(0, QColor(255, 255, 246, 250));
            glow.setColorAt(.35, QColor(255, 233, 80, 180));
            glow.setColorAt(1, QColor(255, 182, 22, 0));
            p.setPen(Qt::NoPen);
            p.setBrush(glow);
            p.drawEllipse(target, radius, radius);
        }
    }
    p.restore();
}

inline int battleBoltFlashOpacity(int ms, int power) {
    for (int strike = 0; strike < std::clamp(power, 0, 8); ++strike) {
        const int age = ms - 150 * strike;
        if (age < 110 || age >= 340) continue;
        if ((age - 110) % 90 < 36) return 210;
    }
    return 0;
}

inline void drawBattleBoltContact(QPainter &p, const QRegion &bodyMask, QPoint origin,
                                  QPointF target, int ms, int power) {
    if (bodyMask.isEmpty() || ms < 0) return;
    p.save();
    p.setClipRegion(bodyMask.translated(origin));
    drawBattleBolt(p, target, ms, power);
    const int flash = battleBoltFlashOpacity(ms, power);
    if (flash > 0) {
        p.setOpacity(flash / 255.);
        p.setPen(Qt::NoPen);
        p.setBrush(Qt::white);
        p.drawRect(bodyMask.boundingRect().translated(origin));
    }
    p.restore();
}
} // namespace dsp
