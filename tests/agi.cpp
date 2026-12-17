#include "Agi.h"
#include <QDir>
#include <QFile>
int main(int argc, char **argv) {
    if (argc < 2)
        return 1;
    QFile file(argv[1]);
    if (!file.open(QIODevice::ReadOnly))
        return 2;
    auto b = file.readAll();
    auto a = dsp::legacy::Agi::load(b);
    if (!a || dsp::legacy::Agi::load(b.left(6000)))
        return 3;
    QImage blank(256, 256, QImage::Format_ARGB32_Premultiplied);
    blank.fill(Qt::transparent);
    auto render = [&](int ms) {
        QImage img = blank;
        QPainter p(&img);
        a->paint(p, img.rect(), ms);
        p.end();
        return img;
    };
    if (render(-1) != blank || render(a->durationMs) != blank || render(200) != render(200) ||
        render(500) == render(200))
        return 4;
    for (int i = 0; i * 1000 < 30 * a->durationMs; ++i) {
        auto img = render(i * 1000 / 30);
        if (img == blank)
            return 5;
        if (argc == 3 &&
            !img.save(QDir(argv[2]).filePath(QString("agi%1.png").arg(i, 3, 10, QChar('0')))))
            return 6;
    }
}
