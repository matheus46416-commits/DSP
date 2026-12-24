#include "SimulationPolicies.h"
#include <QCoreApplication>
#include <cstdlib>
#include <cstdio>
#include <limits>

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    using namespace dsp::simulation;
    const auto check = [](bool ok, const char *message) {
        if (!ok) {
            std::fprintf(stderr, "FAIL: %s\n", message);
            std::exit(1);
        }
    };

    check(stageAfterDelta(0, 1) == 1 && stageAfterDelta(0, -1) == -1,
          "positive and negative stage deltas");
    check(stageAfterDelta(4, 1) == 4 && stageAfterDelta(-4, -1) == -4,
          "stage cap remains stable");
    check(stageAfterDelta(0, std::numeric_limits<int>::max()) == 4 &&
          stageAfterDelta(0, std::numeric_limits<int>::min()) == -4,
          "extreme stage deltas saturate without overflow");
    check(stageAfterDelta(99, 0) == 4 && stageAfterDelta(-99, 0) == -4,
          "out of range stages are normalized");
    check(stageMultiplier(-4) == .5 && stageMultiplier(0) == 1. &&
          stageMultiplier(4) == 2. && stageMultiplier(99) == 2. &&
          combinedStageMultiplier(4, 4) == 1. &&
          combinedStageMultiplier(4, 0) == 2. &&
          combinedStageMultiplier(0, 4) == .5,
          "separate positive and negative stage limits compose multiplicatively");

    check(conditionDuration("poison", 0) == 3 && conditionDuration("poison", 6) == 9,
          "poison duration endpoints");
    check(conditionDuration("sleep", 3) == 6 && conditionDuration("sleep", 99) == 9,
          "sleep duration and bounded random input");
    check(conditionDuration("absence") == 2 && conditionDuration("curse") == 3 &&
          conditionDuration("burn") == 1 && conditionDuration("berserk") == 3,
          "fixed multi-turn durations");
    check(conditionDuration("panic") == 2 && conditionDuration("charm") == 2 &&
          conditionDuration("stone") == -1 && conditionDuration("shock") == 1,
          "mind, permanent, and default durations");
    check(conditionDuration(QString()) == 0,
          "empty condition has no duration");

    dsp::DemonCatalog catalog;
    QString error;
    check(catalog.load(QStringLiteral(JACKFROST_SOURCE_DIR) + "/catalog/legacy-test-fixture.json", &error),
          "load battle fixture");
    dsp::DemonManager manager(catalog);
    const auto fast = manager.summon("JackFrost", QPoint(0, 0), &error);
    const auto foe = manager.summon("BlackFrost", QPoint(300, 0), &error);
    check(!fast.isEmpty() && !foe.isEmpty(), "summon duration fixtures");
    manager.instances[fast].stats.speed = 100;
    manager.instances[fast].tactic = "attack";
    manager.instances[foe].stats.speed = 1;
    manager.instances[foe].tactic = "attack";
    dsp::TeamBattleController battle(manager, catalog, [](quint32) { return 0; });
    check(battle.start({fast}, {foe}, &error), "start condition duration battle");
    const auto actor = battle.currentActor();
    const int hpBefore = manager.instances.value(actor).stats.hp;
    check(battle.applyItemCondition(actor, "poison", "self", 1) == QStringList{actor},
          "apply one-turn poison to current actor");
    const auto event = battle.step();
    check(!event.actor.isEmpty(), "resolve poisoned actor turn");
    for (int i = 0; i < 20 && battle.status(actor) == "poison"; ++i) {
        manager.advance(1.0);
        battle.advance();
    }
    check(manager.instances.value(actor).stats.hp == hpBefore - 5,
          "one-turn poison applies its end-of-turn damage");
    check(battle.status(actor).isEmpty(), "one-turn condition expires after its full actor turn");
    return 0;
}
