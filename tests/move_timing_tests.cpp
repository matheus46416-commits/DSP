#include "Core.h"
#include "MoveTiming.h"
#include <QCoreApplication>
#include <QFile>
#include <QJsonDocument>
#include <QTemporaryDir>
#include <cstdlib>
#include <iostream>
using namespace dsp;
static void check(bool ok, const char *message) { if (!ok) { std::cerr << message << '\n'; std::exit(1); } }
int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    const QJsonObject actions{{"cast", QJsonArray{QJsonObject{{"duration_ms",200}}, QJsonObject{{"duration_ms",400}}}}};
    const QJsonObject frameRule{{"action","cast"},{"effect_frame",2}};
    const auto timing = moveTiming(frameRule, actions);
    check(timing && timing->duration == .6 && timing->effect == .2, "frame timing");
    check(!moveTiming(QJsonObject{{"action","cast"},{"effect_frame",3}},actions), "invalid frame");
    check(!moveTiming(QStringLiteral("cast"),actions), "legacy timing");
    const QJsonObject rule{{"action","attack"},{"effect_ms",200},{"duration_ms",600}};
    check(moveTiming(rule,{}).has_value(), "temporal timing");
    QFile source(QStringLiteral(JACKFROST_SOURCE_DIR) + "/catalog/legacy-test-fixture.json");
    check(source.open(QIODevice::ReadOnly), "fixture open");
    auto data = QJsonDocument::fromJson(source.readAll()).array();
    for (qsizetype i=0; i<data.size(); ++i) {
        auto item=data[i].toObject();
        if (item["id"] == "JackFrost") { item["moveAnimations"]=QJsonObject{{"physical",rule}}; data[i]=item; }
    }
    QTemporaryDir dir; QFile file(dir.filePath("timing.json"));
    check(file.open(QIODevice::WriteOnly), "fixture write"); file.write(QJsonDocument(data).toJson()); file.close();
    DemonCatalog catalog; check(catalog.load(file.fileName()), "catalog");
    // The live renderer supplies completion of the entire visual effect.
    // Check both outcomes without relying on wall-clock sleeps or a GUI.
    for (bool lethal : {false, true}) {
        DemonManager m(catalog);
        const auto a=m.summon("JackFrost",{}), b=m.summon("JackFrost",{});
        m.instances[a].stats.mp=0;
        m.instances[b].stats.hp=lethal?1:m.instances[b].stats.hp;
        const int hp=m.instances[b].stats.hp;
        TeamBattleController battle(m,catalog,[](quint32){return 0u;});
        check(battle.start({a},{b}), "presentation start");
        check(battle.step().skill=="physical", "presentation attack");
        int effects=0;
        bool animatingEffect=true;
        const auto startEffect=[&](const CombatImpact &event) {
            check(event.target==b && !event.visual.isEmpty(), "effect target");
            ++effects;
        };
        const auto effectPlaying=[&](const QString &id) { return id==b && animatingEffect; };
        m.advance(.2);
        check(!battle.advance(startEffect,effectPlaying) && effects==1 &&
              m.instances[b].stats.hp==hp && m.instances[b].animation.state()=="idle",
              "effect starts before any damage");
        m.advance(2.);
        check(!battle.advance(startEffect,effectPlaying) && battle.busy() &&
              m.instances[b].stats.hp==hp && !m.instances[b].removing && effects==1,
              "unfinished effect blocks HP change, hurt, exorcism and next turn");
        animatingEffect=false;
        const auto impact=battle.advance(startEffect,effectPlaying);
        check(impact && impact->damage>0 && m.instances[b].stats.hp==hp-impact->damage &&
              m.instances[b].animation.state()=="hurt" && !m.instances[b].removing,
              "effect completion applies damage and starts hurt even at zero HP");
        if (lethal) {
            check(m.instances[b].stats.hp==0 && battle.active(), "zero HP retains visible hurt");
            m.advance(.3);
            check(!battle.advance(startEffect,effectPlaying) && !m.instances[b].removing &&
                  m.instances[b].animation.state()=="hurt", "fatal hurt is not interrupted");
            m.advance(.4);
            check(!battle.advance(startEffect,effectPlaying) && m.instances[b].removing &&
                  m.instances[b].animation.state()=="exorcise", "exorcism follows completed hurt");
            m.advance(2.);
            battle.advance(startEffect,effectPlaying);
            check(!m.instances.contains(b) && !battle.active(), "battle finishes after exorcism");
        }
    }
    {
        auto spriteData=data;
        for (qsizetype i=0; i<spriteData.size(); ++i) {
            auto entry=spriteData[i].toObject();
            if (entry["id"]!="JackFrost") continue;
            entry["model"]="test-sprite.png";
            entry["spriteActions"]=QJsonObject{{"hurt", QJsonArray{
                QJsonObject{{"duration_ms",500}}, QJsonObject{{"duration_ms",700}}}}};
            entry["visual"]=QJsonObject{{"animationSpeed",.5}};
            spriteData[i]=entry;
        }
        QFile spriteFile(dir.filePath("hurt-duration.json"));
        check(spriteFile.open(QIODevice::WriteOnly),"timed hurt fixture");
        spriteFile.write(QJsonDocument(spriteData).toJson()); spriteFile.close();
        DemonCatalog spriteCatalog;
        check(spriteCatalog.load(spriteFile.fileName()),"timed hurt catalog");
        DemonManager spriteManager(spriteCatalog);
        const auto id=spriteManager.summon("JackFrost",{});
        spriteManager.instances[id].stats.hp=0;
        check(spriteManager.playDamage(id),"timed hurt starts");
        spriteManager.advance(2.);
        check(!spriteManager.instances[id].removing && spriteManager.instances[id].animation.state()=="hurt",
              "honor full sprite frame durations and playback rate");
        spriteManager.advance(.5);
        check(spriteManager.instances[id].removing,"timed hurt then exorcise");
    }
    for (int scenario=0; scenario<4; ++scenario) {
        DemonManager m(catalog); const auto a=m.summon("JackFrost",{}), b=m.summon("JackFrost",{});
        m.instances[a].stats.mp=0;
        TeamBattleController battle(m,catalog,[](quint32){return 0u;});
        check(battle.start({a},{b}), "start"); const int hp=m.instances[b].stats.hp;
        check(battle.step().skill=="physical", "physical attack");
        m.advance(.1); check(!battle.advance() && m.instances[b].stats.hp==hp, "no early effect");
        if (scenario==1) battle.cancel();
        if (scenario==2) m.play(a,"hurt");
        if (scenario==3) m.instances.remove(b);
        m.advance(.1); const auto impact=battle.advance();
        if (scenario==0) {
            check(impact && m.instances[b].stats.hp<hp && m.instances[a].animation.state()=="attack", "effect during attack");
            const int after=m.instances[b].stats.hp;
            battle.advance(); check(m.instances[b].stats.hp==after && battle.turn()==1, "once only");
        } else { check(!impact && !battle.active() && battle.turn()==0, "interrupted or cancelled"); }
    }
}
