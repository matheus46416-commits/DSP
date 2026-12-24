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
    if (dsp::battleBoltFlashOpacity(0, 1) != 0 ||
        dsp::battleBoltFlashOpacity(110, 1) != 210 ||
        dsp::battleBoltFlashOpacity(146, 1) != 0 ||
        dsp::battleBoltFlashOpacity(200, 1) != 210 ||
        dsp::battleBoltFlashOpacity(360, 1) != 0 ||
        dsp::battleBoltFlashOpacity(260, 2) != 210)
        return 10;
    QImage contact(120, 120, QImage::Format_ARGB32_Premultiplied);
    const QRegion body(QRect(30, 25, 60, 80));
    const auto contactFrame = [&](int ms) {
        contact.fill(Qt::transparent);
        QPainter painter(&contact);
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(35, 65, 130));
        painter.drawEllipse(30, 25, 60, 80);
        dsp::drawBattleBoltContact(painter, body, {}, {60., 70.}, ms, 1);
        painter.end();
        return contact.copy();
    };
    const auto approach = contactFrame(70);
    const auto flash = contactFrame(110);
    const auto normal = contactFrame(146);
    const auto restored = contactFrame(360);
    const QColor basePixel = approach.pixelColor(78, 60);
    const QColor whitePixel = flash.pixelColor(78, 60);
    const QColor pulseOffPixel = normal.pixelColor(78, 60);
    const QColor restoredPixel = restored.pixelColor(78, 60);
    if (whitePixel.red() < 200 || whitePixel.green() < 200 || whitePixel.blue() < 200 ||
        basePixel == whitePixel || pulseOffPixel != basePixel || restoredPixel != basePixel)
        return 11;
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
