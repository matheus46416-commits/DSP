#pragma once
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QImage>
#include <QPainter>
#include <algorithm>
#include <array>

namespace dsp {
struct Encounter {
    static constexpr float duration = 1.6f;
    static float fadeOut(double seconds) {
        return float(std::clamp(1. - seconds / 1.6, 0., 1.));
    }
    static constexpr float revealAt = 0.f;
    static constexpr int frames = 64;
    static int frame(float seconds) {
        return std::clamp(int(seconds * frames / duration), 0, frames - 1);
    }
    // The color packets use the original 15 and 20 ticks at 30 Hz.
    static float opacity(float seconds) {
        return std::clamp(seconds / .6f, 0.f, 1.f);
    }
    static float color(float seconds) {
        const float t = std::clamp((seconds - 1.f) / (duration - 1.f), 0.f, 1.f);
        return t * t * (3.f - 2.f * t);
    }
    static void tintSprite(QImage &sprite, float seconds) {
        if (color(seconds) >= 1.f)
            return;
        sprite = sprite.convertToFormat(QImage::Format_ARGB32_Premultiplied);
        QPainter p(&sprite);
        p.setCompositionMode(QPainter::CompositionMode_SourceAtop);
        p.fillRect(sprite.rect(), QColor(0, 0, 0, qRound(255 * (1 - color(seconds)))));
    }
    static const QImage &image(int index) {
        static const auto root = [] {
            for (const auto &base : {QCoreApplication::applicationDirPath(), QDir::currentPath(),
                                     QStringLiteral(JACKFROST_SOURCE_DIR)}) {
                QString dir = base + "/vfx/encounter/";
                if (QFileInfo::exists(dir + "000.png"))
                    return dir;
            }
            return QString();
        }();
        // Decode each frame once, sharing the scaled cache across all summons.
        static std::array<QImage, frames> images;
        auto &img = images.at(index);
        if (img.isNull() && !root.isEmpty()) {
            QImage original(root + QStringLiteral("%1.png").arg(index, 3, 10, QChar('0')));
            if (!original.isNull())
                img = original.scaled(256, 440, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
                          .convertToFormat(QImage::Format_ARGB32_Premultiplied);
        }
        return img;
    }
    static void paint(QPainter &p, const QRectF &ground, float seconds, double screenTop = 0) {
        if (seconds < 0 || seconds >= duration || ground.isEmpty())
            return;
        const auto &img = image(frame(seconds));
        if (img.isNull())
            return;
        // In the source, (256,758) is the contact point of the beam and floor.
        const auto feet = ground.center();
        const double w = ground.width() * 512. / 400.;
        const double top = feet.y() - screenTop;
        if (top <= 0)
            return;
        p.save();
        p.setRenderHint(QPainter::SmoothPixmapTransform);
        // Stretch only the upper lightning. Keep the impact and shadow at ground scale.
        const double base = std::min(top / 758., w / 512.);
        const double split = feet.y() - 246. * base;
        const double left = feet.x() - w / 2;
        p.drawImage(QRectF(left, screenTop, w, split - screenTop), img, QRectF(0, 0, 256, 256));
        p.drawImage(QRectF(left, split, w, 368. * base), img, QRectF(0, 256, 256, 184));
        p.restore();
    }
};
} // namespace dsp
