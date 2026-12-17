#pragma once
#include "NocturneVfx.h"
#include <QHash>
#include <QImage>
#include <QPainter>
#include <QPainterPath>
#include <cmath>

namespace dsp::status {
inline QString canonical(const QString &key) {
    if (key == "confuse")
        return "panic";
    if (key == "silence")
        return "mute";
    if (key == "paralysis" || key == "paralyze" || key == "paralyzed")
        return "shock";
    return key;
}
inline QString burst(const QString &effect, const QString &skill) {
    if (skill == "hama" || skill == "hamaon" || skill == "mahama" || skill == "mahamaon")
        return "hama";
    static const QStringList keys{"heal",  "cleanse", "revive", "charm",  "sleep",     "shock",
                                  "burn",  "bind",    "mute",   "poison", "infection", "panic",
                                  "fear",  "stun",    "freeze", "stone",  "curse",     "absence",
                                  "blind", "berserk", "slow"};
    const auto key = canonical(effect);
    return keys.contains(key) ? key : QString();
}
inline int duration(const QString &key) {
    if (key == "hama")
        return 2110;
    if (key == "heal" || key == "cleanse" || key == "revive")
        return 1200;
    return 700;
}
// Convert additive game textures to premultiplied alpha for transparent desktops.
inline const QImage &texture(const QString &name) {
    static QHash<QString, QImage> cache;
    auto it = cache.constFind(name);
    if (it != cache.cend())
        return it.value();
    QImage img(":/vfx/status/" + name + "_0.png");
    img = img.convertToFormat(QImage::Format_ARGB32_Premultiplied);
    if (name != "dokuro" && name != "stoneb" && name != "fire20" && name != "konran00" &&
        name != "so01c") {
        for (int y = 0; y < img.height(); ++y) {
            auto row = reinterpret_cast<QRgb *>(img.scanLine(y));
            for (int x = 0; x < img.width(); ++x) {
                auto c = row[x];
                row[x] =
                    qRgba(qRed(c), qGreen(c), qBlue(c), std::max({qRed(c), qGreen(c), qBlue(c)}));
            }
        }
    }
    return cache.insert(name, img).value();
}
inline void paint(QPainter &p, QRectF body, const QString &key, double seconds,
                  bool transient = false) {
    if (body.isEmpty() || key.isEmpty())
        return;
    constexpr double tau = 6.28318530718;
    const double u = std::clamp(seconds * 1000 / duration(key), 0., 1.);
    const double h = body.height(), w = body.width(),
                 s = std::clamp(std::sqrt(h * w), .52 * h, 1.3 * h);
    const auto c = body.center();
    p.save();
    p.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    p.translate(c);
    p.setPen(Qt::NoPen);
    const auto wave = [](double a) { return a - std::floor(a); };
    const auto glow = [&](double x, double y, double rx, double ry, QColor color) {
        p.save();
        p.translate(x, y);
        p.scale(rx, ry);
        QRadialGradient grad(0, 0, 1);
        grad.setColorAt(0, color);
        color.setAlpha(0);
        grad.setColorAt(1, color);
        p.setBrush(grad);
        p.drawEllipse(QPointF(), 1., 1.);
        p.restore();
    };
    const auto stamp = [&](QString name, double x, double y, double width, double height,
                           double opacity, double angle = 0, int tile = 0, int cols = 1,
                           int rows = 1) {
        const auto &im = texture(name);
        const int tw = im.width() / cols, th = im.height() / rows;
        p.save();
        p.setOpacity(p.opacity() * std::clamp(opacity, 0., 1.));
        p.translate(x, y);
        p.rotate(angle);
        p.drawImage(QRectF(-width / 2, -height / 2, width, height), im,
                    QRect(tile % cols * tw, tile / cols * th, tw, th));
        p.restore();
    };
    if (key == "heal" || key == "revive" || key == "cleanse") {
        const bool revive = key == "revive";
        const QColor light = revive             ? QColor(255, 213, 114)
                             : key == "cleanse" ? QColor(95, 255, 211)
                                                : QColor(101, 212, 255);
        const double radius = std::max(w, h) * (.28 + .38 * std::min(1., u * 1.65));
        p.setOpacity(std::min({1., u * 12, (1 - u) * 4}));
        glow(0, 0, radius, radius, QColor(light.red(), light.green(), light.blue(), 165));
        p.save();
        p.setOpacity(p.opacity() * std::clamp((u - .3) * 3, 0., 1.));
        for (int i = 0; i < 17; ++i) {
            p.rotate(360. / 17);
            QLinearGradient g(0, 0, 0, -radius * 1.45);
            g.setColorAt(0, QColor(255, 255, 255, 145));
            g.setColorAt(.6, QColor(179, 150, 255, 64));
            g.setColorAt(1, Qt::transparent);
            p.setBrush(g);
            p.drawPolygon(QPolygonF{
                {0, 0}, {-.095 * radius, -radius * 1.45}, {.095 * radius, -radius * 1.45}});
        }
        p.restore();
        if (u > .12 && u < .83) {
            p.save();
            p.setOpacity(p.opacity() * std::sin((u - .12) / .71 * tau / 2));
            QRadialGradient bubble(0, 0, radius);
            bubble.setColorAt(0, Qt::transparent);
            bubble.setColorAt(.78, QColor(130, 205, 255, 30));
            bubble.setColorAt(.96, QColor(light.red(), light.green(), light.blue(), 135));
            bubble.setColorAt(1, QColor(235, 255, 255, 200));
            p.setBrush(bubble);
            p.drawEllipse(QPointF(), radius, radius);
            p.restore();
        }
        for (int i = 0; i < 24; ++i) {
            double a = i * 2.4 + u * 2, phase = wave(i * .38197 + u), x = std::sin(a) * s * .59,
                   y = (.49 - phase) * h * 1.34;
            double d = s * (.09 + .23 * std::pow(std::sin(phase * tau), 4));
            glow(x, y, d * .45, d * .45, QColor(light.red(), light.green(), light.blue(), 130));
            stamp("so024", x, y, d, d, std::sin(phase * tau / 2), a * 10);
        }
    } else if (key == "hama") {
        p.setOpacity(std::min({1., u * 8, (1 - u) * 5}));
        glow(0, h * .46, s * .94, s * .18, QColor(255, 233, 185, 235));
        for (int i = 0; i < 6; ++i) {
            double a = tau * i / 6 + u * 7;
            stamp("so01c", std::sin(a) * s * .38, (.38 - u * .95) * h + std::cos(a) * s * .13,
                  .14 * s, .29 * s, std::min(1., (1 - u) * 2), 90 + 25 * std::sin(a));
        }
        double flash = std::exp(-std::pow((u - .72) * 8, 2));
        glow(0, 0, s * .83, h * .85, QColor(255, 249, 225, int(255 * flash)));
        stamp("so024", 0, 0, s * 2.2, h * 2, flash);
    } else {
        // An attempted spell can miss. Only the persistent condition draws its emblem.
        if (transient) {
            p.setOpacity(std::sin(u * tau / 2));
            const auto color = key == "panic"                      ? QColor(255, 45, 23, 139)
                               : key == "charm"                    ? QColor(255, 80, 159, 114)
                               : key == "poison" || key == "curse" ? QColor(178, 62, 255, 136)
                                                                   : QColor(95, 175, 255, 118);
            glow(0, h * .3, s * .83, h * .48, color);
            for (int i = 0; i < 12; ++i) {
                const double a = i * tau / 12 + u * 3;
                const double y = h * (.5 - wave(u + i * .31));
                glow(s * .46 * std::sin(a), y, s * .25, s * .32, color);
            }
            p.restore();
            return;
        }
        const double head = std::max(-c.y() + .15 * s, -h * .46);
        if (key == "charm" || key == "sleep" || key == "poison" || key == "infection") {
            const bool love = key == "charm", asleep = key == "sleep", sick = !love && !asleep;
            const int count = sick ? 8 : 3;
            for (int i = 0; i < count; ++i) {
                double t = wave(seconds * (asleep ? .48 : .73) + double(i) / count);
                double x = s * (sick ? .43 * std::sin(i * 2.4 + t)
                                     : .24 * std::sin(i * 2.4 + t * 3) + (asleep ? .17 : 0.));
                double y =
                    sick ? h * (.48 - t) : std::max(-c.y() + .1 * s, head + s * (.21 - .47 * t));
                double d = s * (.08 + .14 * t), a = std::sin(t * tau / 2);
                glow(x, y, d, d,
                     love                 ? QColor(255, 47, 119, int(135 * a))
                     : asleep             ? QColor(113, 195, 255, int(91 * a))
                     : key == "infection" ? QColor(77, 245, 98, int(155 * a))
                                          : QColor(185, 37, 255, int(175 * a)));
                if (love)
                    stamp("chaheart", x, y, d, d, a, 12 * std::sin(t * tau));
                else
                    stamp(asleep ? "sleep" : "poison", x, y, d, d, a, 0, std::min(3, int(t * 4)), 2,
                          2);
            }
            if (key == "infection")
                stamp("poison0", 0, 0, s, h, .45);
        } else if (key == "blind" || key == "berserk" || key == "slow" || key == "mute" ||
                   key == "bind" || key == "absence") {
            const bool face = key == "blind" || key == "mute";
            const auto size = face ? QSizeF(.73 * s, .58 * s) : QSizeF(1.23 * s, 1.12 * h);
            const auto anchor = face ? QPointF(0, head + .12 * s) : QPointF();
            nocturne::sample(p, nocturne::resolve(key), anchor, size,
                             .34 + .20 * std::sin(seconds * 3.6));
        } else if (key == "stone") {
            glow(0, 0, w * .68, h * .71, QColor(115, 108, 98, 201));
            for (int i = 0; i < 19; ++i) {
                const double x = .4 * w * std::sin(i * 2.4), y = h * (.4 - .042 * i);
                const double d = s * (.24 + .10 * std::cos(i * 3.3));
                stamp("stoneb", x, y, d, d * .82, .71, i * 54);
            }
            for (int i = 0; i < 5; ++i) {
                double t = wave(seconds * .55 + i * .21);
                stamp("stoneb", .52 * w * std::cos(i * 3.), h * (t - .44), s * .09, s * .08,
                      std::sin(t * tau / 2), t * 180);
            }
        } else if (key == "freeze") {
            glow(0, h * .44, w * .71, s * .16, QColor(102, 220, 255, 212));
            for (int i = 0; i < 7; ++i) {
                double x = (i - 3) * w * .145, y = h * (.50 - .045 * std::abs(i - 3)),
                       length = h * (.94 - .091 * std::abs(i - 3) + .106 * std::sin(i * 4.5));
                double r = w * .15;
                QPointF tip(x * 1.31, y - length);
                QLinearGradient grad(tip, QPointF(x, y));
                grad.setColorAt(0, QColor(223, 255, 255, 199));
                grad.setColorAt(.45, QColor(67, 160, 230, 52));
                grad.setColorAt(1, QColor(102, 215, 255, 157));
                p.setBrush(grad);
                p.drawPolygon(QPolygonF{{x - r, y - length * .12},
                                        {x - r * .72, y - length * .74},
                                        tip,
                                        {x + r, y - length * .68},
                                        {x + r * .7, y - .04 * h},
                                        {x, y}});
                p.setBrush(QColor(255, 255, 255, 58));
                p.drawPolygon(QPolygonF{tip, {x + r, y - length * .68}, {x, y}});
                stamp("freeze01", tip.x(), tip.y(), s * .28, s * .28,
                      .5 + .5 * std::sin(seconds * 5 + i * 4));
            }
        } else if (key == "shock") {
            int frame = int(seconds * 18);
            for (int i = 0; i < 5; ++i) {
                double x = w * (.21 * i - .42), y = h * .13 * std::sin(frame + i);
                stamp("kanden0", x, y, s * .26, h * .81, .96, 18 * std::sin(frame * 2 + i),
                      (frame + i * 3) % 16, 8, 2);
            }
        } else if (key == "panic" || key == "stun" || key == "fear") {
            for (int i = 0; i < 4; ++i) {
                double a = seconds * 4 + i * tau / 4, d = s * (.15 + .04 * std::cos(a));
                stamp(key == "fear"   ? "dokuro"
                      : key == "stun" ? "freeze01"
                                      : "konran00",
                      .34 * s * std::sin(a), head + .085 * s * std::cos(a), d, d, .97,
                      key == "fear" ? 12 * std::sin(a) : a * 42, 0, key == "fear" ? 2 : 1);
            }
        } else if (key == "burn") {
            for (int i = 0; i < 9; ++i) {
                double t = wave(seconds * 1.5 + i * .31), x = s * .38 * std::sin(i * 5 + t),
                       y = h * (.35 - .68 * t);
                glow(x, y, .16 * s, .29 * s, QColor(255, 79, 4, int(182 * std::sin(t * tau / 2))));
                stamp("fire20", x, y, .17 * s, .42 * s, .69 * std::sin(t * tau / 2),
                      i % 2 ? 16 : -14);
            }
        } else if (key == "curse") {
            stamp("dokuro", 0, head + .05 * s, .32 * s, .34 * s, .81 + .16 * std::sin(seconds * 5),
                  0, 0, 2);
            glow(0, 0, w * .57, h * .61, QColor(130, 0, 175, 100));
        }
    }
    p.restore();
}
} // namespace dsp::status
