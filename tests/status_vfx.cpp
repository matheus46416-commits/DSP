#include "StatusVfx.h"
#include "StatusAppearance.h"
#include <QDir>
#include <QGuiApplication>

int main(int argc, char **argv) {
    QGuiApplication app(argc, argv);
    const auto charmTint = dsp::status::appearanceTint("charm");
    if (charmTint.x() <= charmTint.y() || charmTint.z() <= charmTint.y() || charmTint.w() <= 0.F) return 10;
    const auto stoneTint = dsp::status::appearanceTint("stone");
    if (stoneTint.x() != stoneTint.y() || stoneTint.y() != stoneTint.z() || stoneTint.w() != 1.F) return 11;
    if (!dsp::status::usesLowHpIdle("infection") || !dsp::status::usesLowHpIdle("charm")) return 12;
    using namespace dsp::status;
    if (burst("light", "mahamaon") != "hama" || burst("fire", "agi") != "" ||
        burst("confuse", "") != "panic" || burst("silence", "") != "mute" ||
        burst("paralysis", "") != "shock")
        return 1;
    for (QString name : {"chaheart", "sleep", "kanden0", "dokuro", "poison", "poison0", "stoneb",
                         "freeze01", "konran00", "so024", "so01c", "fire20"}) {
        const auto &im = texture(name);
        if (im.isNull() || (name == "chaheart" && qAlpha(im.pixel(0, 0))))
            return 2;
    }
    // A failed cast must never display the ailment icon.
    QImage cast(120, 160, QImage::Format_ARGB32_Premultiplied);
    cast.fill(Qt::transparent);
    QPainter spell(&cast);
    paint(spell, QRectF(20, 40, 80, 100), "charm", .35, true);
    spell.end();
    if (qAlpha(cast.pixel(60, 120)) == 0 || qAlpha(cast.pixel(60, 4)) != 0)
        return 7;
    const QStringList keys{"charm", "freeze",  "shock",  "sleep", "heal",  "poison",  "infection",
                           "panic", "stun",    "fear",   "burn",  "stone", "curse",   "mute",
                           "bind",  "cleanse", "revive", "hama",  "blind", "berserk", "slow"};
    const QStringList labels{
        "Encanto",  "Gelo",     "Paralisia",    "Sono",        "Cura",         "Veneno",
        "Infecção", "Pânico",   "Atordoamento", "Medo",        "Queimadura",   "Pedra",
        "Maldição", "Silêncio", "Imobilização", "Purificação", "Ressurreição", "Hama",
        "Cegueira", "Fúria",    "Lentidão"};
    const QImage sprite(QStringLiteral(JACKFROST_SOURCE_DIR "/catalog/portraits/JackFrost.png"));
    if (sprite.isNull())
        return 3;
    for (int n = 0; n < (argc > 1 ? 72 : 1); ++n) {
        QImage sheet(1260, 648, QImage::Format_ARGB32_Premultiplied);
        sheet.fill(QColor("#171827"));
        QPainter canvas(&sheet);
        for (int i = 0; i < keys.size(); ++i) {
            const auto key = keys[i];
            if (burst(key, key) != key)
                return 4;
            QImage layer(180, 216, sheet.format());
            layer.fill(Qt::transparent);
            const auto empty = layer;
            QPainter p(&layer);
            bool shortEffect = duration(key) > 700;
            double t = argc > 1 ? n / 24. : .53;
            if (key == "panic" && t < .7)
                paint(p, QRectF(50, 48, 80, 128), key, t, true);
            if (!shortEffect || t * 1000 < duration(key))
                paint(p, QRectF(50, 48, 80, 128), key, t, shortEffect);
            p.end();
            if (argc == 1 && empty == layer) {
                qWarning("empty %s", qPrintable(key));
                return 5;
            }
            canvas.save();
            canvas.translate(i % 7 * 180, i / 7 * 216);
            canvas.fillRect(2, 2, 176, 212, QColor("#2b2c40"));
            canvas.drawImage(QRect(50, 48, 80, 128), sprite);
            canvas.drawImage(0, 0, layer);
            canvas.setPen(Qt::white);
            canvas.drawText(QRect(0, 182, 180, 26), Qt::AlignCenter, labels[i]);
            canvas.restore();
        }
        canvas.end();
        if (argc > 1 &&
            !sheet.save(QDir(argv[1]).filePath(QStringLiteral("%1.png").arg(n, 3, 10, QChar('0')))))
            return 6;
    }
}
