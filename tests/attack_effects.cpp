#include "BattleStrike.h"
#include "AttackEffect.h"
#include <cstdio>

int main(int argc, char **argv) {
    if (argc != 2)
        return 1;
    if (dsp::fallbackStrike("almighty") != "megido" ||
        dsp::fallbackStrike("impact") != "physical" || !dsp::fallbackStrike("fire").isEmpty())
        return 8;
    for (int y : {90, 280}) {
        QImage bolt(180, 340, QImage::Format_ARGB32_Premultiplied);
        for (int ms : {50, 110, 360}) {
            bolt.fill(Qt::transparent);
            QPainter painter(&bolt);
            dsp::drawBattleBolt(painter, {90., double(y)}, ms, 1);
            painter.end();
            if ((qAlpha(bolt.pixel(90, 0)) > 0) != (ms < 360) ||
                (qAlpha(bolt.pixel(90, y)) > 0) != (ms == 110))
                return 9;
        }
    }
    QString root = QString::fromLocal8Bit(argv[1]);
    QFile file(root + "/vfx/attacks/index.json");
    if (!file.open(QIODevice::ReadOnly))
        return 2;
    const auto entries = QJsonDocument::fromJson(file.readAll()).object();
    if (entries.size() < 230 || dsp::AttackEffect::load("unmapped_test_skill", root).frames)
        return 3;
    for (const auto &skill : entries.keys()) {
        auto effect = dsp::AttackEffect::load(skill, root);
        if (!effect.frames || !effect.sheet.hasAlphaChannel())
            return 4;
        if (effect.source(0).topLeft() != QPoint() ||
            effect.source(effect.duration() - 1) !=
                effect.source(((effect.frames - 1) * 1000 + 29) / 30))
            return 5;
        bool visible = false, changed = false;
        QImage first = effect.sheet.copy(effect.source(0));
        for (int i = 0; i < effect.frames; ++i) {
            auto rect = effect.source((1000 * i + 29) / 30);
            if (!effect.sheet.rect().contains(rect))
                return 6;
            auto frame = effect.sheet.copy(rect);
            changed |= frame != first;
            if (!visible)
                for (int y = 0; y < frame.height() && !visible; ++y) {
                    auto row = reinterpret_cast<const QRgb *>(frame.constScanLine(y));
                    for (int x = 0; x < frame.width(); ++x)
                        if (qAlpha(row[x]) > 64) {
                            visible = true;
                            break;
                        }
                }
        }
        if (!visible || !changed) {
            fprintf(stderr, "%s\n", qPrintable(skill));
            return 7;
        }
    }
    printf("%lld animations checked\n", static_cast<long long>(entries.size()));
}
