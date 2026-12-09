#include "Service.h"
#include <QApplication>
#include <QTemporaryDir>
#include <QFile>
#include <cstdio>
#include <cstdlib>
#include <cmath>
namespace dsp {
struct SimulationCoordinationTestAccess {
    static void check(bool ok, const char *message) {
        if (!ok) { std::fprintf(stderr, "FAIL: %s\n", message); std::exit(1); }
    }
    static void run() {
        QTemporaryDir dir;
        check(dir.isValid(), "temporary directory");
        qputenv("DSP_DATA_DIR", dir.path().toUtf8());
        Service s;
        check(s.catalog.load(QStringLiteral(JACKFROST_SOURCE_DIR) + "/catalog/logic-test-fixture.json"), "catalog");
        const auto a = s.manager.summon("JackFrost", {});
        const auto b = s.manager.summon("JackFrost", {});
        check(!a.isEmpty() && !b.isEmpty(), "summon");
        const double age = s.manager.instances[a].age;
        s.paused = true;
        s.tick();
        check(s.manager.instances[a].age == age, "paused tick does not advance age");
        s.paused = false;
        s.advanceInstances(.2);
        check(std::abs(s.manager.instances[a].age - age - .2) < 1e-8, "advance age");
        auto &unit = s.manager.instances[a];
        unit.stats.hp -= 1;
        const int hp = unit.stats.hp;
        unit.recoveryElapsed = 29.9;
        s.dirty = false;
        s.recoverInstances(.2);
        check(unit.stats.hp == hp + 1 && s.dirty, "recovery marks dirty");
        s.battleElapsed = .2;
        s.scheduleBattleTurn(.2);
        check(s.battleElapsed == .2, "inactive battle does not schedule");
        unit.animation.play("idle", {"idle"});
        s.manager.instances[b].animation.play("idle", {"idle"});
        check(s.battle.start({a}, {b}), "start battle");
        unit.stats.hp -= 1;
        const int battleHp = unit.stats.hp;
        unit.recoveryElapsed = 29.9;
        s.recoverInstances(.2);
        check(unit.stats.hp == battleHp && unit.recoveryElapsed == 0., "battle blocks recovery");
        s.battleElapsed = 0.;
        s.scheduleBattleTurn(.2);
        check(s.battleElapsed == .2 && s.battle.turn() == 0, "wait before turn threshold");
        s.scheduleBattleTurn(.2);
        check(s.battleElapsed == 0., "threshold resets timer");
        s.battle.cancel();
        s.config.values["reminders"] = QJsonArray{QJsonObject{{"due", 0}, {"text", "expired"}}, QJsonObject{{"due", 9e15}, {"text", "future"}}};
        s.dirty = false;
        s.processReminders();
        check(s.dirty && s.config.values["reminders"].toArray().size() == 1, "only expired reminder removed");
        s.dirty = false;
        s.processReminders();
        check(!s.dirty, "future reminder leaves state unchanged");
    }
};
}
int main(int argc, char **argv) { QApplication app(argc, argv); dsp::SimulationCoordinationTestAccess::run(); }
