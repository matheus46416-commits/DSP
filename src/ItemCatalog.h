#pragma once
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QList>
#include <QMap>
#include <QRectF>
#include <QRegion>
#include <QStringList>
#include <algorithm>
#include <cmath>

namespace dsp {
/* DSP_ITEMS_UPDATE_V1 */
struct ItemEffect {
    QString resource;
    int percent = 0;
    int amount = 0;  // absolute HP/SP recovery (mutually exclusive preference over percent when non-zero)
    bool nextBattle = false;
    bool personal = false;  // stage applies to collector only (personalDefense)
    QString kind = "resource", stat;
    QString condition, target = "self";
    int turns = 2;
    int stages = 0, durationSeconds = 20;
    double scale = 1.25;
    int apply(int current, int maximum) const {
        if (amount != 0) {
            if (amount > 0)
                return std::clamp(current + amount, 0, std::max(0, maximum));
            return std::max(0, current + amount);
        }
        return std::clamp(current + qRound(maximum * percent / 100.), 0, std::max(0, maximum));
    }
};
struct ItemDefinition {
    QString id, name, model;
    QImage image;
    QList<QImage> frames;
    int size = 28;
    ItemEffect effect;
};
class ItemCatalog {
    QMap<QString, ItemDefinition> definitions;
public:
    QStringList ids() const { return definitions.keys(); }
    const ItemDefinition *find(const QString &id) const {
        const auto it = definitions.constFind(id);
        return it == definitions.cend() ? nullptr : &it.value();
    }
    QStringList load(const QString &catalogRoot) {
        definitions.clear();
        QStringList errors;
        const QDir dir(QDir(catalogRoot).filePath("items"));
        for (const auto &filename : dir.entryList({"*.json"}, QDir::Files, QDir::Name)) {
            QFile file(dir.filePath(filename));
            QJsonParseError parse;
            if (!file.open(QIODevice::ReadOnly)) { errors << filename; continue; }
            const auto doc = QJsonDocument::fromJson(file.readAll(), &parse);
            const auto o = doc.object(), visual = o.value("visual").toObject(), effect = o.value("effect").toObject();
            ItemDefinition d;
            d.id = o.value("id").toString(); d.name = o.value("name").toString(d.id);
            d.size = visual.value("sizePx").toInt(28);
            d.effect.resource = effect.value("resource").toString();
            d.effect.percent = effect.value("percent").toInt();
            d.effect.amount = effect.value("amount").toInt();
            d.effect.personal = effect.value("personal").toBool(false);
            const QString trigger = effect.value("trigger").toString();
            d.effect.nextBattle = trigger == "nextBattle";
            d.effect.kind = effect.value("kind").toString("resource");
            d.effect.stat = effect.value("stat").toString();
            d.effect.condition = effect.value("condition").toString();
            d.effect.target = effect.value("target").toString("self");
            d.effect.turns = effect.value("turns").toInt(2);
            d.effect.stages = effect.value("stages").toInt();
            d.effect.durationSeconds = effect.value("durationSeconds").toInt(20);
            d.effect.scale = effect.value("scale").toDouble(1.25);
            const bool validResource =
                d.effect.kind == "resource" &&
                (d.effect.resource == "hp" || d.effect.resource == "sp") &&
                ((d.effect.amount != 0 && d.effect.amount >= -10000 && d.effect.amount <= 10000) ||
                 (d.effect.percent != 0 && d.effect.percent >= -100 && d.effect.percent <= 100)) &&
                QStringList{"self", "allies"}.contains(d.effect.target);
            const bool validEffect =
                validResource ||
                (d.effect.kind == "scale" && d.effect.scale >= .5 && d.effect.scale <= 2. &&
                 d.effect.durationSeconds >= 1 && d.effect.durationSeconds <= 300) ||
                (d.effect.kind == "stage" &&
                 QStringList{"attack", "defense", "accuracy", "magic", "evasion"}.contains(d.effect.stat) &&
                 d.effect.stages != 0 && std::abs(d.effect.stages) <= 4) ||
                (d.effect.kind == "encounter" && !d.effect.nextBattle) ||
                (d.effect.kind == "condition" && d.effect.nextBattle &&
                 QStringList{"charm", "sleep", "poison", "shock", "freeze", "panic", "mute", "fear", "burn", "curse", "berserk"}
                     .contains(d.effect.condition) &&
                 QStringList{"self", "allies", "enemies", "everyone"}.contains(d.effect.target) &&
                 d.effect.turns >= 1 && d.effect.turns <= 10);
            if (parse.error != QJsonParseError::NoError || !doc.isObject() || d.id.isEmpty() ||
                definitions.contains(d.id) || d.size < 12 || d.size > 128 ||
                (trigger != "contact" && trigger != "nextBattle") ||
                !validEffect) {
                errors << filename; continue;
            }
            const QString type = visual.value("type").toString();
            if (type == "square") {
                const QColor color(visual.value("color").toString("#ff0000"));
                if (!color.isValid()) { errors << filename; continue; }
                d.image = QImage(d.size, d.size, QImage::Format_ARGB32_Premultiplied);
                d.image.fill(color);
                d.frames.append(d.image);
            } else {
                const QString asset = QDir::cleanPath(visual.value("path").toString());
                if (asset.isEmpty() || QDir::isAbsolutePath(asset) || asset == ".." || asset.startsWith("../")) {
                    errors << filename; continue;
                }
                const QFileInfo info(dir.filePath(asset));
                const QString root = dir.canonicalPath() + "/";
                if (!info.isFile() || !info.canonicalFilePath().startsWith(root)) { errors << filename; continue; }
                if (type == "image") {
                    QImage atlas;
                    if (!atlas.load(info.absoluteFilePath())) { errors << filename; continue; }
                    const QJsonArray rect = visual.value("rect").toArray();
                    if (!rect.isEmpty()) {
                        if (rect.size() != 4) { errors << filename; continue; }
                        const QRect crop(rect.at(0).toInt(-1), rect.at(1).toInt(-1),
                                         rect.at(2).toInt(-1), rect.at(3).toInt(-1));
                        if (crop.x() < 0 || crop.y() < 0 || crop.width() <= 0 || crop.height() <= 0 ||
                            !atlas.rect().contains(crop)) { errors << filename; continue; }
                        atlas = atlas.copy(crop);
                    }
                    const int frameCount = visual.value("frameCount").toInt(1);
                    if (frameCount < 1 || frameCount > 16) { errors << filename; continue; }
                    if (frameCount > 1) {
                        const int frameWidth = visual.value("frameWidth").toInt();
                        const int frameHeight = visual.value("frameHeight").toInt();
                        if (frameWidth <= 0 || frameHeight <= 0 ||
                            frameWidth * frameCount > atlas.width() || frameHeight > atlas.height()) {
                            errors << filename; continue;
                        }
                        for (int frame = 0; frame < frameCount; ++frame)
                            d.frames.append(atlas.copy(frame * frameWidth, 0, frameWidth, frameHeight));
                    } else d.frames.append(atlas);
                    if (!d.frames.isEmpty()) d.image = d.frames.first();
                } else if (type == "model" && QStringList{"glb", "gltf", "obj", "dae"}.contains(info.suffix().toLower()))
                    d.model = info.absoluteFilePath();
                if (d.image.isNull() && d.model.isEmpty()) { errors << filename; continue; }
            }
            definitions.insert(d.id, d);
        }
        return errors;
    }
};
// Trim the union of opaque pixels across an animation, preserving frame registration.
inline QList<QImage> trimItemFrameMargins(QList<QImage> frames) {
    QRect bounds;
    for (const auto &frame : frames) {
        const auto image = frame.convertToFormat(QImage::Format_ARGB32);
        int left = image.width(), top = image.height(), right = -1, bottom = -1;
        for (int y = 0; y < image.height(); ++y) {
            const auto *row = reinterpret_cast<const QRgb *>(image.constScanLine(y));
            for (int x = 0; x < image.width(); ++x) {
                if (!qAlpha(row[x])) continue;
                left = std::min(left, x); right = std::max(right, x);
                top = std::min(top, y); bottom = std::max(bottom, y);
            }
        }
        if (right >= left)
            bounds = bounds.united(QRect(QPoint(left, top), QPoint(right, bottom)));
    }
    if (bounds.isValid())
        for (auto &frame : frames)
            if (frame.rect().contains(bounds))
                frame = frame.copy(bounds);
    return frames;
}
inline QRect itemImageTargetRect(QSize source, QSize viewport, double pulse, int bob) {
    if (source.isEmpty() || viewport.width() < 5 || viewport.height() < 5) return {};
    const QSize base = source.scaled(viewport - QSize(4, 4), Qt::KeepAspectRatio);
    const double scale = std::clamp(pulse, .94, 1.);
    const QSize dimensions(std::max(1, qRound(base.width() * scale)),
                           std::max(1, qRound(base.height() * scale)));
    return QRect(QPoint((viewport.width() - dimensions.width()) / 2,
                        (viewport.height() - dimensions.height()) / 2 + std::clamp(bob, -1, 1)),
                 dimensions);
}
struct ItemFall {
    QPointF position;
    double velocity = 0, age = 0, landedAge = 0;
    int size = 28;
    QRectF bounds() const { return QRectF(position, QSizeF(size, size)); }
    QRectF advance(double dt, double floor) {
        dt = std::clamp(dt, 0., .25);
        const auto old = bounds();
        age += dt;
        velocity = std::min(480., velocity + 650. * dt);
        position.setY(std::min(floor - size, position.y() + velocity * dt));
        if (position.y() >= floor - size) landedAge += dt;
        return old.united(bounds());
    }
};
inline bool itemTouchesBody(const QRectF &swept, const QRegion &body) {
    return !body.intersected(QRegion(swept.toAlignedRect())).isEmpty();
}
struct PendingItem { QString name; ItemEffect effect; };
using PendingItems = QMap<QString, QList<PendingItem>>;
inline QList<PendingItem> takeBattleItems(PendingItems &pending, const QString &id) {
    return pending.take(id);
}
}
