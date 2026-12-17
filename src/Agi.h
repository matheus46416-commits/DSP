#pragma once
#include "LegacyBed.h"
#include <QPainter>

namespace dsp::legacy {
// Impact only. Timing and projection are fitted to the reference clip.
// BED delay is not a confirmed start time.
struct Agi {
    Layer sparks, flame;
    static constexpr int durationMs = 1350;
    static std::optional<Agi> load(QByteArrayView bytes) {
        auto s = layer(bytes, 0), f = layer(bytes, 1);
        if (!s || !f || s->frames.size() != 1 || f->frames.size() != 12 || s->emitter.count != 90 ||
            f->emitter.count != 12)
            return {};
        // Convert the black-backed light maps for source-over on transparent widgets.
        for (auto *atlas : {&s->atlas, &f->atlas}) {
            for (int y = 0; y < atlas->height(); ++y) {
                auto pixel = atlas->scanLine(y);
                for (int x = 0; x < atlas->width(); ++x, pixel += 4) {
                    int light = std::max({pixel[0], pixel[1], pixel[2]});
                    if (!light) {
                        pixel[3] = 0;
                        continue;
                    }
                    pixel[0] = 255;
                    pixel[1] = int(pixel[1]) * 222 / light;
                    pixel[2] = int(pixel[2]) * 105 / light;
                    pixel[3] = light;
                }
            }
        }
        return Agi{std::move(*s), std::move(*f)};
    }
    void paint(QPainter &target, QRectF bounds, int ms) const {
        if (ms < 0 || ms >= durationMs || bounds.isEmpty())
            return;
        // Accumulate light in isolation so blending cannot brighten the entire widget.
        QImage light(256, 256, QImage::Format_ARGB32_Premultiplied);
        light.fill(Qt::transparent);
        QPainter p(&light);
        p.translate(128, 128);
        p.setCompositionMode(QPainter::CompositionMode_Plus);
        p.setRenderHint(QPainter::SmoothPixmapTransform);
        double t = double(ms) / durationMs;
        auto draw = [&](const Layer &l, bool spark) {
            auto &e = l.emitter;
            for (unsigned i = 0; i < e.count; ++i) {
                // Stable distribution independent of repaint frequency.
                double phase = i * 2.39996323;
                double seed = std::fmod(i * .41421356237, 1.);
                double birth = spark ? seed * .29 : .56 * i / (e.count - 1);
                double age = (t - birth) / (spark ? .31 + .20 * seed : .44);
                if (age < 0 || age >= 1)
                    continue;
                double ticks = age * (spark ? 10 : 18);
                double theta = phase + ticks * e.angleSpeed * .017453293;
                double x = e.radius * std::cos(phase) * (.22 - .17 * age) +
                           e.amplitude * .35 * std::sin(theta + ticks * e.amplitudeSpeed) * age;
                double y =
                    28 + std::sin(phase) * e.radius * .10 +
                    ticks * (e.rise + e.riseRange * std::cos(phase) - .5 * e.acceleration * ticks);
                double envelope = std::sin(age * 3.14159265);
                double scale = e.scale * (spark ? 1.7 : 3.1) * (.65 + .4 * envelope);
                // Crossfade the luminous frames before the atlas breaks into debris.
                double frame = spark ? 0. : age * 5;
                auto stamp = [&](size_t index, double weight) {
                    const auto &q = l.frames[index];
                    double w = (q[2].x - q[0].x) * scale * (1 - .55 * age);
                    double h = (q[2].y - q[0].y) * scale * (1 + age * .5);
                    p.setOpacity(weight * envelope * (spark ? .075 : .60));
                    p.drawImage(QRectF(x - w / 2, y - h / 2, w, h), l.atlas,
                                QRectF(q[0].u * l.atlas.width(), q[0].v * l.atlas.height(),
                                       (q[2].u - q[0].u) * l.atlas.width(),
                                       (q[2].v - q[0].v) * l.atlas.height()));
                };
                size_t k = size_t(frame);
                stamp(k, 1 - (frame - k));
                if (!spark)
                    stamp(k + 1, frame - k);
            }
        };
        double flash = std::exp(-t * 10);
        double radius = 52 + 74 * flash;
        QRadialGradient glow(0, 22 - 70 * t, radius);
        glow.setColorAt(0, QColor(255, 105, 8, int((125 + 120 * flash) * (1 - t))));
        glow.setColorAt(1, QColor(255, 32, 0, 0));
        p.fillRect(light.rect().translated(-128, -128), glow);
        draw(sparks, true);
        draw(flame, false);
        p.end();
        double side = std::min(bounds.width(), bounds.height());
        target.save();
        target.setRenderHint(QPainter::SmoothPixmapTransform);
        target.drawImage(QRectF(bounds.center() - QPointF(side / 2, side / 2), QSizeF(side, side)),
                         light);
        target.restore();
    }
};
} // namespace dsp::legacy
