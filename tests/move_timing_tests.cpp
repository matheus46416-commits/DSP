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
