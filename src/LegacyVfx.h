#pragma once
#include <QByteArrayView>
#include <QImage>
#include <QtEndian>
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <optional>

namespace dsp::legacy {
struct Header {
    quint16 major, minor;
    float version;
};
inline std::optional<Header> header(QByteArrayView b) {
    if (b.size() < 16)
        return {};
    Header h{qFromLittleEndian<quint16>(b.data()), qFromLittleEndian<quint16>(b.data() + 4),
             std::bit_cast<float>(qFromLittleEndian<quint32>(b.data() + 12))};
    if (h.major > 4 || !std::isfinite(h.version))
        return {};
    return h;
}

// Input starts at the block header, eight bytes before TMX0.
inline QImage texture(QByteArrayView b) {
    if (b.size() < 64 || b.sliced(8, 4) != "TMX0")
        return {};
    auto p = reinterpret_cast<const uchar *>(b.data());
    const quint32 size = qFromLittleEndian<quint32>(p + 4);
    const int w = qFromLittleEndian<quint16>(p + 18), h = qFromLittleEndian<quint16>(p + 20);
    const int format = p[22];
    const int colors = format == 19 ? 256 : format == 20 ? 16 : 0;
    const int bits = colors == 256 ? 8 : colors ? 4 : format == 0 ? 32 : format == 2 ? 16 : 0;
    const qint64 count = qint64(w) * h;
    if (!bits || !count || count > 16777216 || p[16] != bool(colors) || p[17] || size > b.size() ||
        size != 64 + colors * 4 + (count * bits + 7) / 8)
        return {};
    QImage result(w, h, QImage::Format_RGBA8888);
    if (result.isNull())
        return {};
    const auto pixels = p + 64 + colors * 4;
    auto dst = result.bits();
    for (int i = 0; i < count; ++i, dst += 4) {
        if (format == 2) {
            const auto v = qFromLittleEndian<quint16>(pixels + 2 * i);
            for (int j = 0; j < 3; ++j)
                dst[j] = ((v >> (5 * j)) & 31) * 255 / 31;
            dst[3] = v & 32768 ? 255 : 0;
            continue;
        }
        int index = i;
        if (colors == 256) {
            index = pixels[i];
            if ((index & 24) == 8 || (index & 24) == 16)
                index ^= 24;
        } else if (colors)
            index = (pixels[i / 2] >> (4 * (i % 2))) & 15;
        const auto color = p + 64 + 4 * index;
        std::copy_n(color, 3, dst);
        dst[3] = std::min(255, 2 * color[3]);
    }
    return result;
}
} // namespace dsp::legacy

namespace dsp::legacy {
struct SmokeOffset {
    quint32 count, originalCount, delay;
    qint32 frame, timing;
    bool loop;
    float scale, radius, rise, angleSpeed, amplitude, amplitudeSpeed, acceleration, riseRange,
        amplitudeRange;
};
inline std::optional<SmokeOffset> smokeOffset(QByteArrayView b) {
    const auto h = header(b);
    if (!h || h->major != 1 || h->minor != 11 || h->version != 1.03f || b.size() < 32)
        return {};
    const qint64 base = 32LL + qFromLittleEndian<quint32>(b.data() + 20);
    if (base + 512 > b.size())
        return {};
    const auto p = b.data() + base;
    auto u = [p](int i) { return qFromLittleEndian<quint32>(p + i); };
    auto f = [&](int i) { return std::bit_cast<float>(u(i)); };
    if (u(160) != 336)
        return {};
    for (int i = 344; i <= 372; i += 4)
        if (!std::isfinite(f(i)))
            return {};
    if (!std::isfinite(f(16)))
        return {};
    return SmokeOffset{u(32),        u(36),  u(164), qint32(u(40)), qint32(u(340)),
                       bool(p[336]), f(16),  f(344), f(348),        f(352),
                       f(356),       f(360), f(364), f(368),        f(372)};
}

struct Vertex {
    float x, y, u, v;
};
using Quad = std::array<Vertex, 4>;
// P2A animation record, 24 bytes. UV coordinates use four fractional bits.
inline std::optional<Quad> frameQuad(QByteArrayView record, QSize atlas) {
    if (record.size() < 24 || atlas.isEmpty())
        return {};
    auto word = [record](int i) { return qFromLittleEndian<quint16>(record.data() + 2 * i); };
    const float x = -float(qint16(word(2))), y = -float(qint16(word(3)));
    const float w = word(0), h = word(1);
    const float u = word(4) / (16.f * atlas.width()), v = word(5) / (16.f * atlas.height());
    const float s = word(6) / (16.f * atlas.width()), t = word(7) / (16.f * atlas.height());
    if (!w || !h || u >= s || v >= t || s > 1 || t > 1)
        return {};
    return Quad{{{x, y, u, v}, {x + w, y, s, v}, {x + w, y + h, s, t}, {x, y + h, u, t}}};
}
} // namespace dsp::legacy
