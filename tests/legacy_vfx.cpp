#include "LegacyVfx.h"
#include <QFile>
#include <cstdio>
using namespace dsp::legacy;
int main(int argc, char **argv) {
    if (argc == 2) {
        QFile input;
        if (!input.open(stdin, QIODevice::ReadOnly))
            return 1;
        const auto bytes = input.readAll();
        if (QByteArrayView(argv[1]) == "header") {
            auto h = header(bytes);
            if (!h)
                return 2;
            printf("%u %u %.3f\n", unsigned(h->major), unsigned(h->minor), double(h->version));
            return 0;
        }
        if (QByteArrayView(argv[1]) == "smoke") {
            auto e = smokeOffset(bytes);
            if (!e)
                return 5;
            printf("%u %u %u %d %g %g %g\n", e->count, e->originalCount, e->delay, e->timing,
                   e->radius, e->rise, e->scale);
            return 0;
        }
        if (QByteArrayView(argv[1]) == "quad") {
            if (bytes.size() < 4)
                return 6;
            auto q = frameQuad(QByteArrayView(bytes).sliced(4),
                               QSize(qFromLittleEndian<quint16>(bytes.data()),
                                     qFromLittleEndian<quint16>(bytes.data() + 2)));
            if (!q)
                return 7;
            for (auto v : *q)
                printf("%g %g %g %g\n", v.x, v.y, v.u, v.v);
            return 0;
        }
        auto image = texture(bytes);
        if (image.isNull())
            return 3;
        return fwrite(image.constBits(), 1, image.sizeInBytes(), stdout) ==
                       size_t(image.sizeInBytes())
                   ? 0
                   : 4;
    }
    QByteArray record = QByteArray::fromHex("400040002000200000000000f003b0020000000000000000");
    auto q = frameQuad(record, {256, 128});
    if (!q || q->at(0).x != -32 || q->at(2).y != 32 || q->at(2).u != 63.f / 256 ||
        frameQuad(record.chopped(1), {256, 128}) || smokeOffset(record))
        return 8;
    QByteArray b(64, 0);
    b.replace(8, 4, "TMX0");
    b[18] = 2;
    b[20] = 1;
    if (header(b.first(15)) || !texture(b).isNull())
        return 1;
    for (int f : {0, 2, 19, 20}) {
        auto t = b;
        t[22] = f;
        t[16] = f >= 19;
        t.resize(64 + (f == 0 ? 8 : f == 2 ? 4 : f == 19 ? 1026 : 65), 0);
        qToLittleEndian<quint32>(t.size(), t.data() + 4);
        t[64] = 31;
        t[65] = char(128);
        t[67] = char(128);
        if (f == 19) {
            t[64 + 16 * 4] = 31;
            t[67 + 16 * 4] = char(128);
            t[t.size() - 2] = 8;
        }
        if (f == 20)
            t.back() = 0x10;
        auto img = texture(t);
        if (img.isNull() || img.pixelColor(0, 0).red() != (f == 2 ? 255 : 31) ||
            img.pixelColor(0, 0).alpha() != 255 || !texture(t.chopped(1)).isNull())
            return 2;
    }
    return 0;
}
