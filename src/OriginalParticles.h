#pragma once
#include "InteractionEffectFrames.h"
#include <QCache>
#include <QFile>
#include <QJsonDocument>
#include <QPainter>

namespace dsp {
inline void paintLegacyInteractionSprite(QPainter &painter, const InteractionSprite &sprite,
                                   QPointF center, double age, double remaining, int size = 0) {
    static const auto manifest = [] {
        QFile file(":/vfx/vfx_manifest.json");
        return InteractionEffectFrames(file.open(QIODevice::ReadOnly)
                                           ? QJsonDocument::fromJson(file.readAll()).object()
                                           : QJsonObject{});
    }();
    const auto frame = manifest.select(sprite, age, remaining);
    if (!frame)
        return;
    const QString &file = frame->file;
    const QString key = file + QLatin1Char(':') + QString::number(sprite.tint);
    // QCache's default cost is one per entry, which did not bound GPU-adjacent
    // CPU image memory when large effect frames or tint variants were loaded.
    // Costs are KiB, so the shared sprite cache is capped at roughly 32 MiB.
    static QCache<QString, QImage> cache(32 * 1024);
    const QImage *image = cache.object(key);
    QImage uncached;
    if (!image) {
        uncached = QImage(":/" + file).convertToFormat(QImage::Format_ARGB32);
        if (sprite.tint != 0xffffffffu) {
            const QColor tint = QColor::fromRgba(sprite.tint);
            for (int y = 0; y < uncached.height(); ++y) {
                auto *row = reinterpret_cast<QRgb *>(uncached.scanLine(y));
                for (int x = 0; x < uncached.width(); ++x) {
                    const QRgb p = row[x];
                    row[x] = qRgba(qRed(p) * tint.red() / 255, qGreen(p) * tint.green() / 255,
                                   qBlue(p) * tint.blue() / 255, qAlpha(p) * tint.alpha() / 255);
                }
            }
        }
        if (!uncached.isNull()) {
            const qsizetype kib = (uncached.sizeInBytes() + 1023) / 1024;
            if (kib > 0 && kib <= cache.maxCost()) {
                cache.insert(key, new QImage(uncached), int(kib));
                image = cache.object(key);
            }
        }
        // Oversized frames remain renderable without evicting the cache or
        // being retained indefinitely. Invalid files are not cached either.
        if (!image)
            image = &uncached;
    }
    if (image->isNull())
        return;
    painter.save();
    painter.setOpacity(sprite.opacity * (sprite.fade ? std::clamp(remaining * 4., 0., 1.) : 1.));
    painter.setCompositionMode(sprite.additive ? QPainter::CompositionMode_Plus
                                               : QPainter::CompositionMode_SourceOver);
    const bool smooth = frame->smooth;
    painter.setRenderHint(QPainter::SmoothPixmapTransform, smooth);
    const QSize dimensions = smooth && size > 0
                                 ? image->size().scaled(size, size, Qt::KeepAspectRatio)
                                 : image->size() * std::max(1, sprite.scale);
    painter.translate(center);
    painter.rotate(sprite.angle * age);
    painter.drawImage(QRectF(-dimensions.width() / 2., -dimensions.height() / 2.,
                             dimensions.width(), dimensions.height()),
                      *image);
    painter.restore();
}

inline void paintOriginalParticle(QPainter &painter, const InteractionParticle &particle,
                                  QPoint center) {
    if (!particle.sprite.id.isEmpty()) {
        paintLegacyInteractionSprite(painter, particle.sprite, center, particle.age, particle.remaining,
                               particle.size);
        return;
    }
    const QColor color = QColor::fromRgba(particle.color);
    if (particle.kind == InteractionParticle::Kind::Aura ||
        particle.kind == InteractionParticle::Kind::Smoke) {
        const int radius = particle.size > 0 ? particle.size : 12;
        QRadialGradient gradient(center, radius);
        gradient.setColorAt(0, color);
        gradient.setColorAt(
            .7, particle.kind == InteractionParticle::Kind::Aura ? QColor(0, 0, 0, 72) : color);
        gradient.setColorAt(1, Qt::transparent);
        painter.save();
        painter.setOpacity(std::min(1., particle.remaining * 3.));
        painter.setPen(Qt::NoPen);
        painter.setBrush(gradient);
        painter.drawEllipse(center, radius, radius);
        painter.restore();
        return;
    }
    painter.fillRect(QRect(center, QSize(3, 3)), color);
}
} // namespace dsp
