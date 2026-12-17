#pragma once
#include "AttackEffect.h"
#include <QCache>
#include <QPainter>
#include <algorithm>

namespace dsp::nocturne {
inline QJsonObject readIndex(const QString &file) {
    for (const auto &root : {QCoreApplication::applicationDirPath(), QDir::currentPath(),
                             QStringLiteral(JACKFROST_SOURCE_DIR)}) {
        QFile f(root + "/vfx/attacks/" + file);
        if (f.open(QIODevice::ReadOnly)) {
            auto data = QJsonDocument::fromJson(f.readAll()).object();
            if (!data.isEmpty())
                return data;
        }
    }
    return {};
}
inline const QJsonObject &routes() {
    static const auto table = readIndex("routes.json");
    return table;
}
inline QString resolve(const QString &effect, const QString &skill = {}) {
    static const auto index = readIndex("index.json");
    static const auto names = routes()["skills"].toObject();
    static const auto effects = routes()["effects"].toObject();
    const auto key = skill.trimmed().toLower();
    if (index.contains(key))
        return key;
    if (names.contains(key))
        return names[key].toString();
    if (effects.contains(effect))
        return effects[effect].toString();
    if (index.contains(effect))
        return effect;
    if (names.contains(effect))
        return names[effect].toString();
    return "physical";
}
inline bool desktopBolt(const QString &key) {
    return key == "zio" || key == "mazio" || key == "zionga" || key == "mazionga" ||
           key == "ziodyne" || key == "maziodyne";
}
inline QString sprite(const QString &id) {
    static const auto sprites = routes()["sprites"].toObject();
    return sprites[id].toString();
}
inline AttackEffect clip(const QString &key) {
    // All desktop overlays render on the GUI thread. Share immutable images across actors.
    static QCache<QString, AttackEffect> cache(96 * 1024);
    if (auto *hit = cache.object(key))
        return *hit;
    for (const auto &root : {QCoreApplication::applicationDirPath(), QDir::currentPath(),
                             QStringLiteral(JACKFROST_SOURCE_DIR)}) {
        auto fx = AttackEffect::load(key, root);
        if (fx.frames) {
            cache.insert(key, new AttackEffect(fx), int(fx.sheet.sizeInBytes() / 1024));
            return fx;
        }
    }
    return {};
}
inline void draw(QPainter &p, const AttackEffect &fx, QPointF center, QSizeF size, int elapsed) {
    if (!fx.frames || size.isEmpty() || elapsed < 0 || elapsed >= fx.duration())
        return;
    p.save();
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    p.drawImage(QRectF(center - QPointF(size.width(), size.height()) * .5, size), fx.sheet,
                fx.source(elapsed));
    p.restore();
}
inline void sample(QPainter &p, const QString &key, QPointF center, QSizeF size, double phase) {
    auto fx = clip(key);
    if (fx.frames)
        draw(p, fx, center, size, int(std::clamp(phase, 0., 1.) * (fx.duration() - 1)));
}
} // namespace dsp::nocturne
