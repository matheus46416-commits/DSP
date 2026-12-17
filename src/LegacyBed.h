#pragma once
#include "LegacyVfx.h"
#include <vector>
namespace dsp::legacy {
struct Layer {
    SmokeOffset emitter;
    QImage atlas;
    std::vector<Quad> frames;
};
// Supported subset: BED300 directory with embedded type 1 P2A resources.
inline std::optional<Layer> layer(QByteArrayView bed, int slot) {
    const qint64 entry = 0x9c + 24LL * slot;
    if (slot < 0 || entry + 8 > bed.size() || !bed.startsWith("BED300"))
        return {};
    auto read = [](QByteArrayView b, qint64 i) { return qFromLittleEndian<quint32>(b.data() + i); };
    const qint64 start = read(bed, entry);
    if (start < entry + 8 || start + 32 > bed.size())
        return {};
    const auto b = bed.sliced(start);
    const auto emitter = smokeOffset(b);
    if (!emitter || read(b, 16) != 1)
        return {};
    const auto size = read(b, 20);
    if (size < 28)
        return {};
    const auto a = b.sliced(32, size);
    const qint64 table = read(a, 0), count = read(a, 20);
    if (!count || count > 4096 || table < 28 + count * 24 || table + 8 > size ||
        read(a, table) != 1)
        return {};
    const qint64 offset = read(a, table + 4);
    if (offset < table + 8 || offset >= size)
        return {};
    Layer result{*emitter, texture(a.sliced(offset)), {}};
    if (result.atlas.isNull())
        return {};
    for (int i = 0; i < count; ++i) {
        const auto q = frameQuad(a.sliced(28 + i * 24, 24), result.atlas.size());
        if (!q)
            return {};
        result.frames.push_back(*q);
    }
    return result;
}
} // namespace dsp::legacy
