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
struct ItemEffect {
    QString resource;
    int percent=0;
    bool nextBattle=false;
    QString kind="resource",stat;
    QString condition,target="self";
    int turns=2;
    int stages=0,durationSeconds=20;
    double scale=1.25;
    int apply(int current,int maximum) const {
        return std::clamp(current+qRound(maximum*percent/100.),0,std::max(0,maximum));
    }
};
struct ItemDefinition {
    QString id,name,model;
    QImage image;
    QList<QImage> frames;
    int size=28;
    ItemEffect effect;
};
class ItemCatalog {
    QMap<QString,ItemDefinition> definitions;
public:
    QStringList ids() const { return definitions.keys(); }
    const ItemDefinition *find(const QString &id) const {
        const auto it=definitions.constFind(id);
        return it==definitions.cend()?nullptr:&it.value();
    }
    QStringList load(const QString &catalogRoot) {
        definitions.clear();
        QStringList errors;
        const QDir dir(QDir(catalogRoot).filePath("items"));
        for(const auto &filename:dir.entryList({"*.json"},QDir::Files,QDir::Name)) {
            QFile file(dir.filePath(filename));
            QJsonParseError parse;
            if(!file.open(QIODevice::ReadOnly)) {errors<<filename;continue;}
            const auto doc=QJsonDocument::fromJson(file.readAll(),&parse);
            const auto o=doc.object(), visual=o.value("visual").toObject(), effect=o.value("effect").toObject();
            ItemDefinition d;
            d.id=o.value("id").toString(); d.name=o.value("name").toString(d.id);
            d.size=visual.value("sizePx").toInt(28);
            d.effect.resource=effect.value("resource").toString();
            d.effect.percent=effect.value("percent").toInt();
            const QString trigger=effect.value("trigger").toString();
            d.effect.nextBattle=trigger=="nextBattle";
            d.effect.kind=effect.value("kind").toString("resource");
            d.effect.stat=effect.value("stat").toString();
            d.effect.condition=effect.value("condition").toString();
            d.effect.target=effect.value("target").toString("self");
            d.effect.turns=effect.value("turns").toInt(2);
            d.effect.stages=effect.value("stages").toInt();
            d.effect.durationSeconds=effect.value("durationSeconds").toInt(20);
            d.effect.scale=effect.value("scale").toDouble(1.25);
            const bool validEffect=(d.effect.kind=="resource" && (d.effect.resource=="hp"||d.effect.resource=="sp") && d.effect.percent!=0 && d.effect.percent>=-100 && d.effect.percent<=100) ||
                (d.effect.kind=="scale" && d.effect.scale>=.5 && d.effect.scale<=2. && d.effect.durationSeconds>=1 && d.effect.durationSeconds<=300) ||
                (d.effect.kind=="stage" && QStringList{"attack","defense","accuracy","magic","evasion"}.contains(d.effect.stat) && d.effect.stages!=0 && std::abs(d.effect.stages)<=4) ||
                (d.effect.kind=="encounter" && !d.effect.nextBattle) ||
                (d.effect.kind=="condition" && d.effect.nextBattle &&
                 QStringList{"charm","sleep","poison","shock","freeze","panic","mute","fear","burn","curse","berserk"}.contains(d.effect.condition) &&
                 QStringList{"self","allies","enemies","everyone"}.contains(d.effect.target) &&
                 d.effect.turns>=1 && d.effect.turns<=10);
            if(parse.error!=QJsonParseError::NoError || !doc.isObject() || d.id.isEmpty() ||
               definitions.contains(d.id) || d.size<12 || d.size>128 ||
               (trigger!="contact" && trigger!="nextBattle") ||
               !validEffect) {
                errors<<filename;continue;
            }
            const QString type=visual.value("type").toString();
            if(type=="square") {
                const QColor color(visual.value("color").toString("#ff0000"));
                if(!color.isValid()){errors<<filename;continue;}
                d.image=QImage(d.size,d.size,QImage::Format_ARGB32_Premultiplied);d.image.fill(color);
                d.frames.append(d.image);
            } else {
                const QString asset=QDir::cleanPath(visual.value("path").toString());
                if(asset.isEmpty() || QDir::isAbsolutePath(asset) || asset==".." || asset.startsWith("../")) {errors<<filename;continue;}
                const QFileInfo info(dir.filePath(asset));
                const QString root=dir.canonicalPath()+"/";
                if(!info.isFile() || !info.canonicalFilePath().startsWith(root)) {errors<<filename;continue;}
                if(type=="image") {
                    QImage atlas;
                    if(!atlas.load(info.absoluteFilePath())) {errors<<filename;continue;}
                    const QJsonArray rect=visual.value("rect").toArray();
                    if(!rect.isEmpty()) {
                        if(rect.size()!=4) {errors<<filename;continue;}
                        const QRect crop(rect.at(0).toInt(-1),rect.at(1).toInt(-1),
                                         rect.at(2).toInt(-1),rect.at(3).toInt(-1));
                        if(crop.x()<0 || crop.y()<0 || crop.width()<=0 || crop.height()<=0 ||
                           !atlas.rect().contains(crop)) {errors<<filename;continue;}
                        atlas=atlas.copy(crop);
                    }
                    const int frameCount=visual.value("frameCount").toInt(1);
                    if(frameCount<1 || frameCount>16) {errors<<filename;continue;}
                    if(frameCount>1) {
                        const int frameWidth=visual.value("frameWidth").toInt();
                        const int frameHeight=visual.value("frameHeight").toInt();
                        if(frameWidth<=0 || frameHeight<=0 ||
                           frameWidth*frameCount>atlas.width() || frameHeight>atlas.height()) {
                            errors<<filename;continue;
                        }
                        for(int frame=0;frame<frameCount;++frame)
                            d.frames.append(atlas.copy(frame*frameWidth,0,frameWidth,frameHeight));
                    } else d.frames.append(atlas);
                    if(!d.frames.isEmpty()) d.image=d.frames.first();
                }
                else if(type=="model" && QStringList{"glb","gltf","obj","dae"}.contains(info.suffix().toLower())) d.model=info.absoluteFilePath();
                if(d.image.isNull() && d.model.isEmpty()){errors<<filename;continue;}
            }
            definitions.insert(d.id,d);
        }
        return errors;
    }
};
struct ItemFall {
    QPointF position;
    double velocity=0,age=0,landedAge=0;
    int size=28;
    QRectF bounds() const {return QRectF(position,QSizeF(size,size));}
    QRectF advance(double dt,double floor) {
        dt=std::clamp(dt,0.,.25);
        const auto old=bounds();
        age+=dt;
        velocity=std::min(480.,velocity+650.*dt);
        position.setY(std::min(floor-size,position.y()+velocity*dt));
        if(position.y()>=floor-size) landedAge+=dt;
        return old.united(bounds());
    }
};
inline bool itemTouchesBody(const QRectF &swept,const QRegion &body) {
    return !body.intersected(QRegion(swept.toAlignedRect())).isEmpty();
}
struct PendingItem { QString name; ItemEffect effect; };
using PendingItems=QMap<QString,QList<PendingItem>>;
inline QList<PendingItem> takeBattleItems(PendingItems &pending,const QString &id) {
    return pending.take(id);
}
}
