#pragma once
#include <QJsonObject>
#include <QJsonArray>
#include <QImage>
#include <QDir>
#include <QPointF>
#include <QList>
#include <cmath>
#include <algorithm>
namespace SpriteAction {
struct Frame { int ms = 100; QPointF anchor{.5,1}; QPointF offset{}; double scale=1; };
inline qsizetype sample(const QList<Frame>& frames, double elapsed, bool loop) {
    if (frames.isEmpty()) return 0;
    double total=0; for (const auto &f: frames) total+=f.ms;
    double t=std::max(0.,elapsed)*1000.;
    if (loop) t=std::fmod(t,total);
    for (qsizetype i=0;i<frames.size();++i) { if(t<frames[i].ms) return i; t-=frames[i].ms; }
    return frames.size()-1;
}
inline QImage loadFrame(const QJsonValue &value, const QDir &primary, const QDir &fallback, Frame &meta) {
    const auto obj=value.toObject();
    const QString path=value.isString()?value.toString():obj.value("path").toString();
    if(path.isEmpty() || !QDir::isRelativePath(path) || path.contains('\\') || path.split('/').contains("..") || path.contains(':')) return {};
    QImage image(primary.filePath(path)); if(image.isNull()) image.load(fallback.filePath(path));
    if(image.isNull()) return {};
    if(obj.contains("rect")) {
        const auto r=obj.value("rect").toArray(); if(r.size()!=4) return {};
        const QRect rect(r[0].toInt(-1),r[1].toInt(-1),r[2].toInt(-1),r[3].toInt(-1));
        if(!rect.isValid() || !image.rect().contains(rect)) return {};
        image=image.copy(rect);
    }
    meta.ms=obj.value("duration_ms").toInt(100);
    meta.scale=obj.value("scale").toDouble(1);
    auto point=[&](const QString &key,QPointF &p,double limit) {
        if(!obj.contains(key)) return true;
        const auto a=obj.value(key).toArray(); if(a.size()!=2 || !a[0].isDouble() || !a[1].isDouble()) return false;
        p=QPointF(a[0].toDouble(),a[1].toDouble()); return std::abs(p.x())<=limit && std::abs(p.y())<=limit;
    };
    if(meta.ms<1 || meta.ms>60000 || meta.scale<.1 || meta.scale>4 || !point("anchor",meta.anchor,1) || !point("offset",meta.offset,512)) return {};
    return image;
}
}
