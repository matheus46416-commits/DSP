#pragma once
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QImage>
#include <QJsonDocument>
#include <QJsonObject>

namespace dsp {
struct AttackEffect {
    QImage sheet;
    int frames = 0;
    static constexpr int side = 160, columns = 8;
    int duration() const {
        return (frames * 1000 + 29) / 30;
    }
    QRect source(int ms) const {
        int i = ms * 30 / 1000;
        return {(i % columns) * side, (i / columns) * side, side, side};
    }
    static AttackEffect load(QString skill, const QString &root) {
        if (skill.isEmpty())
            return {};
        QFile index(root + "/vfx/attacks/index.json");
        if (!index.open(QIODevice::ReadOnly))
            return {};
        auto entry =
            QJsonDocument::fromJson(index.readAll()).object().value(skill.toLower()).toObject();
        auto code = entry["code"].toString();
        int count = entry["frames"].toInt();
        if (count < 1 || count > 90 || !code.startsWith("so") || code.contains('/') ||
            code.contains('\\'))
            return {};
        QImage sheet(root + "/vfx/attacks/" + code + ".png");
        if (sheet.isNull() ||
            sheet.size() != QSize(columns * side, ((count + columns - 1) / columns) * side))
            return {};
        return {sheet.convertToFormat(QImage::Format_ARGB32_Premultiplied), count};
    }
};
} // namespace dsp
