#pragma once
#include "InteractionRule.h"
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <cmath>
#include <stdexcept>

namespace dsp {
// Data only: no scripts, paths, desktop actions or arbitrary effect IDs.
inline std::optional<InteractionRule> parseExternalRule(const QByteArray &bytes, const QString &species, QString &error) {
    error.clear();
    try {
        auto require = [](bool ok) { if (!ok) throw std::runtime_error("invalid rule field or unsupported value"); };
        auto number = [&](QJsonValue v, double lo, double hi, bool integer = false) {
            const double n = v.toDouble();
            require(v.isDouble() && std::isfinite(n) && n >= lo && n <= hi && (!integer || std::floor(n)==n));
            return n;
        };
        auto keys = [&](const QJsonObject &o, std::initializer_list<QString> allowed) {
            for (auto it=o.begin(); it!=o.end(); ++it) require(std::find(allowed.begin(),allowed.end(),it.key())!=allowed.end());
        };
        require(bytes.size() <= 65536);
        QJsonParseError pe;
        const auto doc = QJsonDocument::fromJson(bytes,&pe);
        require(pe.error==QJsonParseError::NoError && doc.isObject());
        const auto o=doc.object();
        keys(o,{"version","species","cooldown_ms","nearby","padding","behaviors","cursor_near","cursor_idle","nearest","exclude_dragging","after_targets"});
        require(number(o.value("version"),1,1,true)==1 && !species.isEmpty() && o.value("species").toString()==species);
        InteractionRule r{species,number(o.value("cooldown_ms"),100,3600000,true),
            interactionTrigger::nearby(int(number(o.value("nearby"),0,1000,true))),int(number(o.value("padding"),0,1000,true)),{}};
        require(o.value("behaviors").isArray());
        const auto steps=o.value("behaviors").toArray();
        require(steps.size()<=16);
        if (o.contains("cursor_near")) {
            auto cursor = interactionTrigger::cursorNear(int(number(o.value("cursor_near"),1,1000,true)));
            if (o.contains("cursor_idle")) {
                require(o.value("nearby").toInt()==0);
                r.trigger=interactionTrigger::all({cursor,interactionTrigger::cursorIdle(number(o.value("cursor_idle"),0,60))});
            } else {
                require(o.value("nearby").toInt()>0);
                r.trigger=interactionTrigger::any({cursor,r.trigger});
            }
        } else require(!o.contains("cursor_idle") && o.value("nearby").toInt()>0);
        if(o.contains("nearest")) r.nearest=NearestTarget{int(number(o.value("nearest"),1,1000,true))};
        if(o.contains("exclude_dragging")) { require(o.value("exclude_dragging").isBool()); r.excludeDragging=o.value("exclude_dragging").toBool(); }
        if(o.contains("after_targets")) {
            require(o.value("after_targets").isArray());
            const auto after=o.value("after_targets").toArray(); require(after.size()<=16);
            for(const auto &v:after) {
                require(v.isObject()); const auto a=v.toObject(); const auto type=a.value("type").toString();
                if(type=="work_area_snow") { keys(a,{"type"}); r.afterTargets.emplace_back(WorkAreaSnowBehavior{}); }
                else {
                    keys(a,{"type","color"}); const auto color=unsigned(number(a.value("color"),0,4294967295.,true));
                    if(type=="ice_marker") r.afterTargets.emplace_back(IceMarkerBehavior{color});
                    else if(type=="actor_snow") r.afterTargets.emplace_back(ActorSnowBehavior{color});
                    else require(false);
                }
            }
        }
        require(!steps.isEmpty() || !r.afterTargets.empty());
        for (const auto &v:steps) {
            require(v.isObject()); const auto s=v.toObject(); const auto type=s.value("type").toString();
            if(type=="heal") {
                keys(s,{"type","amount"}); r.behaviors.emplace_back(HealBehavior{int(number(s.value("amount"),1,10000,true))});
            } else if(type=="particle") {
                keys(s,{"type","kind","vx","vy","seconds","color"});
                require(s.value("kind").toString()=="aura");
                r.behaviors.emplace_back(ParticleBehavior{InteractionParticle::Kind::Aura,
                    QPointF(number(s.value("vx"),-1000,1000),number(s.value("vy"),-1000,1000)),
                    number(s.value("seconds"),.01,10),unsigned(number(s.value("color"),0,4294967295.,true))});
            } else if(type=="status") {
                keys(s,{"type","effect","seconds"}); const auto effect=s.value("effect").toString();
                require(effect=="defense" || effect=="slow" || effect=="freeze");
                r.behaviors.emplace_back(StatusBehavior{effect=="defense"?InteractionEffect::Defense:effect=="slow"?InteractionEffect::Slow:InteractionEffect::Freeze,number(s.value("seconds"),.01,60)});
            } else require(false);
        }
        return r;
    } catch(const std::runtime_error &e) { error=QString::fromLatin1(e.what()); return std::nullopt; }
}
inline std::optional<InteractionRule> loadExternalRule(const QString &path,const QString &species,QString &error) {
    QFile file(path);
    if(!file.open(QIODevice::ReadOnly)) { error=file.errorString(); return std::nullopt; }
    return parseExternalRule(file.read(65537),species,error);
}
}
