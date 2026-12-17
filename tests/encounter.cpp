#include "Encounter.h"
using dsp::Encounter;
int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    if (Encounter::opacity(0.f) != 0 || qAbs(Encounter::opacity(.3f)-.5f) > .001f ||
        Encounter::opacity(.6f) != 1 || Encounter::color(1.f) != 0 ||
        qAbs(Encounter::color(1.3f)-.5f) > .001f || Encounter::color(1.6f) != 1)
        return 1;
    QImage pixel(1, 1, QImage::Format_ARGB32_Premultiplied);
    pixel.fill(QColor(160, 80, 40, 128));
    auto black = pixel;
    Encounter::tintSprite(black, .5f);
    if (black.pixelColor(0, 0) != QColor(0, 0, 0, 128))
        return 2;
    auto mid = pixel;
    Encounter::tintSprite(mid, 1.3f);
    if (qAbs(mid.pixelColor(0, 0).red()-80) > 3)
        return 3;
    auto restored = pixel;
    Encounter::tintSprite(restored, 1.6f);
    if (restored != pixel)
        return 4;
    QImage sprite(QStringLiteral(JACKFROST_SOURCE_DIR "/models/Doom/Imp/idle.png"));
    if (sprite.isNull())
        return 5;
    for (int i = 0; i < Encounter::frames; i++) {
        float t = (i + .5f) * Encounter::duration / Encounter::frames;
        if (Encounter::frame(t) != i || Encounter::image(i).isNull())
            return 6;
        if (i == 16) {
            QImage beam(320,420,QImage::Format_ARGB32_Premultiplied);
            beam.fill(Qt::transparent);
            QPainter painter(&beam);
            Encounter::paint(painter,QRectF(54,310,212,80),t);
            painter.end();
            bool visible=false;
            for (int y=0;y<beam.height() && !visible;++y)
                for (int x=0;x<beam.width();++x)
                    if (qAlpha(beam.pixel(x,y))) { visible=true; break; }
            if (!visible) return 8;
        }
        if (argc < 2)
            continue;
        QImage canvas(320, 420, QImage::Format_ARGB32_Premultiplied);
        canvas.fill(QColor("#292632"));
        QPainter p(&canvas);
        Encounter::paint(p, QRectF(54, 310, 212, 80), t);
        auto body = sprite;
        Encounter::tintSprite(body, t);
        p.setOpacity(Encounter::opacity(t));
        p.drawImage(QRect(98, 152, 124, 198), body);
        p.end();
        if (!canvas.save(
                QDir(argv[1]).filePath(QStringLiteral("%1.png").arg(i, 3, 10, QChar('0')))))
            return 7;
    }
}
