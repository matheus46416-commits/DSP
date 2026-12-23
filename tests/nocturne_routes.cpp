#include "NocturneInteractions.h"
#include "StatusVfx.h"
#include <QGuiApplication>
#include <QJsonArray>
#include <QSet>
#include <cstdio>

using namespace dsp::nocturne;
static bool visible(const QImage &img) {
    for (int y = 0; y < img.height(); ++y) {
        auto row = reinterpret_cast<const QRgb *>(img.constScanLine(y));
        for (int x = 0; x < img.width(); ++x)
            if (qAlpha(row[x]) > 10)
                return true;
    }
    return false;
}
static QJsonObject fileData(QString name) {
    QFile f(QStringLiteral(JACKFROST_SOURCE_DIR "/") + name);
    if (!f.open(QIODevice::ReadOnly))
        qFatal("missing input");
    return QJsonDocument::fromJson(f.readAll()).object();
}
int main(int argc, char **argv) {
    QGuiApplication app(argc, argv);
    const auto index = readIndex("index.json");
    const auto names = routes()["skills"].toObject();
    QSet<QString> skills, mapped, heals;
    for (auto d : fileData("catalog/demons.json")["demons"].toArray()) {
        auto items = d.toObject()["skillDetails"].toObject();
        for (auto it = items.begin(); it != items.end(); ++it) {
            if (it.value().toObject()["effect"] == "passive")
                continue;
            const auto name = it.key();
            skills.insert(name);
            if (it.value().toObject()["effect"] == "heal")
                heals.insert(name);
            const auto dest = resolve("", name);
            if (!index.contains(dest))
                return 1;
            if (!index.contains(name)) {
                if (!names.contains(name) || names[name] != dest)
                    return 2;
                mapped.insert(name);
            } else if (dest != name)
                return 3;
        }
    }
    for (auto it = names.begin(); it != names.end(); ++it)
        if (!index.contains(it.value().toString())) {
            qWarning("invalid VFX route: skill=%s target=%s", qPrintable(it.key()),
                     qPrintable(it.value().toString()));
            return 4;
        }
    const QDir characterDir(QStringLiteral(JACKFROST_SOURCE_DIR "/catalog/characters"));
    for (const auto &file : characterDir.entryList({"*.json"},QDir::Files)) {
        QFile input(characterDir.filePath(file));
        if (!input.open(QIODevice::ReadOnly)) return 14;
        const auto definitions=QJsonDocument::fromJson(input.readAll()).object()["skillDetails"].toObject();
        for (auto it=definitions.begin(); it!=definitions.end(); ++it) {
            if (it.value().toObject()["effect"]=="passive") continue;
            skills.insert(it.key());
            const auto name=it.key().trimmed().toLower();
            if (!index.contains(name) && !names.contains(name)) {
                qWarning("missing VFX route: character=%s skill=%s", qPrintable(file), qPrintable(name));
                return 15;
            }
        }
    }
    if (skills.size() < 216)
        return 4;
    for (auto v : routes()["effects"].toObject())
        if (!index.contains(v.toString()))
            return 5;
    if (resolve("fire") != "agi" || resolve("ice") != "bufu" ||
        resolve("impact", "BITE") != "feral bite" ||
        resolve("impact", "espada mestre") != "hassohappa" ||
        resolve("barrier", "amor de nayru") != "makarakarn")
        return 6;
    const auto sprites = fileData("vfx/vfx_manifest.json").keys();
    QImage output(200, 200, QImage::Format_ARGB32_Premultiplied);
    auto original = [&](Kind kind, QString id, double remaining) {
        dsp::InteractionParticle part;
        part.kind = kind;
        part.originalVisual = true;
        part.color = 0xffa94cfa;
        part.remaining = remaining;
        part.age = .25;
        part.sprite.id = id;
        if (id.startsWith("bear-")) {
            part.sprite.count = 6;
            part.sprite.ending = QString(id).replace("-float", "-fade");
        }
        output.fill(Qt::transparent);
        QPainter painter(&output);
        paintParticle(painter, part, {100, 100});
        painter.end();
        return visible(output);
    };
    for (auto kind : {Kind::Spark, Kind::Fragment}) {
        if (!original(kind, {}, .5) || output.pixel(102, 102) != 0xffa94cfa ||
            output.pixel(103, 103) != 0)
            return 11;
    }
    for (auto kind : {Kind::Smoke, Kind::Aura})
        if (!original(kind, {}, .5) || qAlpha(output.pixel(110, 100)) == 0)
            return 12;
    for (auto id : {"note", "soul", "bear-lavanda-float", "bear-rosa-float", "bear-escuro-float"})
        if (!original(Kind::Spark, id, 1.) || !original(Kind::Spark, id, .6))
            return 13;
    auto check = [&](Kind kind, QString id) {
        dsp::InteractionParticle part;
        part.kind = kind;
        part.age = .24;
        part.remaining = .48;
        part.sprite.id = id;
        part.size = 30;
        output.fill(Qt::transparent);
        QPainter painter(&output);
        paintParticle(painter, part, {100, 100});
        painter.end();
        if (!visible(output)) {
            qWarning("empty particle %s %d", qPrintable(id), int(kind));
            return false;
        }
        return true;
    };
    for (auto id : sprites)
        if (!index.contains(sprite(id)) || !check(Kind::Spark, id))
            return 7;
    for (int i = 0; i <= int(Kind::SlimePool); ++i)
        if (!index.contains(particleKey(Kind(i))) || !check(Kind(i), {}))
            return 8;
    qInfo("%d skills, %d aliases, %d sprites, %d particle kinds", int(skills.size()),
          int(mapped.size()), int(sprites.size()), int(Kind::SlimePool) + 1);
    if (argc < 2)
        return 0;
    // Optional raw BGRA preview, one page for each set of 15 adapted skills.
    QStringList all = mapped.values();
    all.sort();
    QFile stream(argv[1]);
    if (!stream.open(QIODevice::WriteOnly))
        return 9;
    const QImage body(QStringLiteral(JACKFROST_SOURCE_DIR "/catalog/portraits/JackFrost.png"));
    if (body.isNull())
        return 9;
    for (int page = 0; page < all.size(); page += 15) {
        const auto keys = all.mid(page, 15);
        QList<dsp::AttackEffect> clips;
        for (const auto &key : keys)
            clips.append(clip(resolve("", key)));
        for (int n = 0; n < 90; ++n) {
            QImage poster(1250, 660, output.format());
            poster.fill(QColor("#101321"));
            QPainter p(&poster);
            for (int i = 0; i < keys.size(); ++i) {
                p.save();
                p.translate(i % 5 * 250, i / 5 * 220);
                p.fillRect(2, 2, 246, 216, QColor("#252940"));
                p.drawImage(QRect(85, 21, 80, 128), body);
                const auto key = resolve("", keys[i]);
                if (heals.contains(keys[i])) {
                    if (n < 36)
                        dsp::status::paint(p, QRectF(85, 21, 80, 128), "heal", n / 30., true);
                } else if (desktopBolt(key)) {
                    dsp::drawBattleBolt(p, {125, 85}, n * 1000 / 30,
                                        key.endsWith("dyne")   ? 3
                                        : key.endsWith("onga") ? 2
                                                               : 1);
                } else {
                    draw(p, clips[i], {125, 85}, {146, 146}, n * 1000 / 30);
                }
                p.setPen(Qt::white);
                p.drawText(QRect(0, 161, 250, 22), Qt::AlignCenter, keys[i].toUpper());
                p.setPen(QColor("#a7c9ec"));
                p.drawText(QRect(0, 183, 250, 22), Qt::AlignCenter,
                           index[resolve("", keys[i])].toObject()["name"].toString());
                p.restore();
            }
            p.end();
            if (stream.write(reinterpret_cast<const char *>(poster.constBits()),
                             poster.sizeInBytes()) != poster.sizeInBytes())
                return 10;
        }
    }
}
