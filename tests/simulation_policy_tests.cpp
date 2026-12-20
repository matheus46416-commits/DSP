#include "SimulationPolicies.h"
#include "WanderPolicy.h"
#include <QCoreApplication>
#include <cstdio>
#include <cstdlib>
#include <cmath>
using namespace dsp;
static void check(bool ok, const char *message) {
    if (!ok) { std::fprintf(stderr, "FAIL: %s\n", message); std::exit(1); }
}
int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    check(approachGround(400,200,.016)==398,"no ground teleport");
    check(approachGround(201,200,.016)==200,"ground correction stops at floor");
    const QRect carrier(40,20,30,100), passenger(10,5,80,175);
    const QPointF grip(65,85);
    const auto attached=passenger.translated(carryAttachment(grip,carrier,passenger,true));
    check(attached.contains(grip.toPoint()),"passenger intersects hand grip");
    check((attached.center()-grip.toPoint()).manhattanLength()<=2,"grip at passenger midpoint");
    // The SP panel ends 33px below the exclusive body bottom. Both
    // differently sized bodies must reach the same last physical pixel.
    const QRect motionBounds(0,0,500,500);
    const int shortGround=hudSafeGround(motionBounds,700,80);
    const int tallGround=hudSafeGround(motionBounds,700,200);
    check(shortGround==587 && tallGround==467,"common ground for short and tall");
    check(shortGround+80+VitalsPanelDepth==700 &&
          tallGround+200+VitalsPanelDepth==700,"HP/SP reaches exact lower pixel");
    check(shortGround+80==tallGround+200,"carry regression shares baseline");
    const QRect panel(0,100,90,34);
    check(capHudOrigin(QPoint(40,650),panel,700).y()+panel.bottom()==700,
          "manual placement can reach physical floor");
    qint64 previous = 1000;
    check(std::abs(simulation::advanceTickTime(1033, previous) - .033) < 1e-9 &&
          previous == 1033, "normal tick");
    check(simulation::advanceTickTime(1033, previous) == 0., "same clock tick");
    check(simulation::advanceTickTime(1000, previous) == 0. && previous == 1000,
          "negative delta clamped");
    check(simulation::advanceTickTime(5000, previous) == .2 && previous == 5000,
          "long delay capped and discarded");
    check(std::abs(simulation::advanceTickTime(5033, previous) - .033) < 1e-9,
          "no catch-up debt");
    double elapsed = .2;
    check(!simulation::turnDue(false, false, .2, elapsed) && elapsed == .2, "inactive");
    check(!simulation::turnDue(true, true, .2, elapsed) && elapsed == .2, "busy");
    check(simulation::turnDue(true, false, .2, elapsed) && elapsed == 0., "due");
    check(!simulation::turnDue(true, false, .2, elapsed) && elapsed == .2, "waiting");
    QStringList messages;
    QJsonArray reminders{QJsonObject{{"due", 10}, {"text", "first"}}, QJsonObject{{"due", 30}, {"text", "future"}}, QJsonObject{{"due", 20}, {"text", "second"}}};
    int calls = 0;
    auto remaining = simulation::expireReminders(reminders, [&] { ++calls; return qint64(20); }, [&](const QString &s) { messages << s; });
    check(calls == 3 && messages == QStringList{"first", "second"}, "clock and notification order");
    check(remaining && remaining->size() == 1 && remaining->at(0) == reminders.at(1), "future preserved");
    check(!simulation::expireReminders(*remaining, [] { return qint64(20); }, [&](const QString &) { check(false, "unexpected notification"); }), "unchanged");
    DemonCatalog catalog;
    check(catalog.load(QStringLiteral(JACKFROST_SOURCE_DIR) + "/catalog/logic-test-fixture.json"), "catalog");
    DemonManager manager(catalog);
    auto a = manager.summon("JackFrost", {}), b = manager.summon("JackFrost", {});
    check(!a.isEmpty() && !b.isEmpty(), "summon");
    for (auto &unit : manager.instances) { --unit.stats.hp; unit.recoveryElapsed = 29.9; }
    int hpA = manager.instances[a].stats.hp, hpB = manager.instances[b].stats.hp;
    QStringList recovered;
    simulation::recover(manager, catalog, .2, [&](const QString &id) { return id == b; }, [&](const QString &id) { recovered << id; });
    check(recovered == QStringList{a} && manager.instances[a].stats.hp == hpA + 1, "recovery notification");
    check(manager.instances[b].stats.hp == hpB && manager.instances[b].recoveryElapsed == 0., "battle blocks recovery");
}
