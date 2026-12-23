#include "SimulationPolicies.h"
#include "WanderPolicy.h"
#include <QCoreApplication>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <limits>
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
    const auto earlyEncounters = simulation::encounterSpecies(catalog, catalog.ids(), 3);
    check(earlyEncounters.contains("Steve") && earlyEncounters.contains("Zombieman") &&
          earlyEncounters.contains("JackFrost") && !earlyEncounters.contains("Thor"),
          "random encounter band follows Demi-Fiend level");
    const auto cappedEncounters = simulation::encounterSpecies(catalog, {"Thor", "JackFrost"}, 99);
    check(cappedEncounters == QStringList{"Thor"}, "sparse high-level roster selects nearest candidate");
    const auto lowEncounters = simulation::encounterSpecies(catalog, catalog.ids(), -50);
    check(lowEncounters.contains("Steve") && !lowEncounters.contains("JackFrost"),
          "encounter level clamps at lower bound");
    check(simulation::encounterSpecies(catalog, {"missing"}, 20).isEmpty(),
          "unknown encounter candidates are ignored");
    check(simulation::battleExperienceReward(100, 10, 10, false) == 1000,
          "equal Demi-Fiend and enemy levels keep base XP");
    check(simulation::battleExperienceReward(100, 10, 16, false) == 769 &&
          simulation::battleExperienceReward(100, 10, 21, false) == 769,
          "six through eleven level deficits use the documented 10/13 multiplier");
    check(simulation::battleExperienceReward(100, 10, 22, false) == 555,
          "twelve level deficit uses the documented 5/9 multiplier");
    check(simulation::battleExperienceReward(140, 10, 10, false) == 1400,
          "higher-level enemies retain the DSP baseline without an unsupported bonus");
    check(simulation::battleExperienceReward(101, 10, 10, false) == 1010 &&
          simulation::battleExperienceReward(109, 10, 10, false) == 1090,
          "fractional enemy averages use integer truncation in the difference and base");
    check(simulation::battleExperienceReward(100, 10, 99, false) == 555 &&
          simulation::battleExperienceReward(990, 10, 1, false) == 9900,
          "documented level thresholds cap scaling and never boost for higher enemies");
    check(simulation::battleExperienceReward(100, 10, 10, true) == 1000,
          "boss flag does not apply an unsupported fivefold reward");
    check(simulation::battleExperienceReward(0, 0, 10, false) == 100,
          "empty defeated set has the legacy fallback");
    check(simulation::battleExperienceReward(100, 10, 0, false) == 1000,
          "missing Demi-Fiend level leaves base XP unchanged");
    check(simulation::battleExperienceReward(std::numeric_limits<int>::max(), 1, 1, true) ==
              std::numeric_limits<int>::max(), "extreme XP reward saturates safely");
    check(simulation::experienceRequiredForNextLevel(1, 7, false) == 255 &&
          simulation::experienceRequiredForNextLevel(1, 64, false) == 160,
          "demon XP threshold uses default-level guide ratio with ceiling");
    check(simulation::experienceRequiredForNextLevel(12, 7, false) == 3060 &&
          simulation::experienceRequiredForNextLevel(12, 1, true) == 1200,
          "threshold scales by current level and keeps protagonist at DSP baseline");
    check(simulation::experienceRequiredForNextLevel(-100, -100, false) == 265 &&
          simulation::experienceRequiredForNextLevel(1000, 1000, false) == 10065,
          "invalid levels clamp and extreme level threshold remains bounded");
    check(simulation::watchfulReserveExperience(5) == 2 &&
          simulation::watchfulReserveExperience(1) == 0 &&
          simulation::watchfulReserveExperience(-5) == 0,
          "Watchful halves active XP with nonnegative integer truncation");
    check(simulation::hitChance(92, 10, 10, 0, false, false, false, false) == 92,
          "base hit chance at equal speed and neutral stages");
    check(simulation::hitChance(92, 13, 10, 0, false, false, false, false) == 98,
          "agility changes hit chance by two points per point");
    check(simulation::hitChance(92, 10, 10, 2, true, true, true, true) == 31,
          "accuracy stages and all four penalties compose before clamping");
    check(simulation::hitChance(0, std::numeric_limits<int>::max(), 1,
                                std::numeric_limits<int>::max(), false, false, false, false) == 99 &&
          simulation::hitChance(100, 1, std::numeric_limits<int>::max(),
                                std::numeric_limits<int>::min(), true, true, true, true) == 25,
          "hit chance clamps extreme offensive and defensive inputs");
    check(simulation::hpSkillCost(301, 10.) == 31 && simulation::hpSkillCost(300, 10.) == 30,
          "HP costs round upward at a fractional boundary");
    check(simulation::hpSkillCost(0, 50.) == 0 && simulation::hpSkillCost(100, -1.) == 0 &&
          simulation::hpSkillCost(std::numeric_limits<int>::max(), 100.) == std::numeric_limits<int>::max(),
          "HP cost handles invalid and extreme inputs");
    check(simulation::healingAmount(100, 10, .25) == 45 &&
          simulation::healingAmount(100, 10, 1.) == 100 &&
          simulation::healingAmount(100, -100, .1) == 0,
          "healing combines max-HP rate and caster magic, then clamps");
    check(simulation::hitCount(2, 5, 0) == 2 && simulation::hitCount(2, 5, 3) == 5 &&
          simulation::hitCount(3, 1, 7) == 3,
          "multi-hit bounds and deterministic inclusive roll");
    check(simulation::randomPowerMultiplier(4, 0) == 1. &&
          simulation::randomPowerMultiplier(4, 3) == 4. &&
          simulation::randomPowerMultiplier(0, 99) == 1.,
          "random-power multiplier preserves one-through-maximum range");
    check(simulation::criticalChance(0, false, 9, 2) == 10 &&
          simulation::criticalChance(47, true, 99, 10) == 47 &&
          simulation::criticalChance(std::numeric_limits<int>::max(), false,
                                     std::numeric_limits<int>::max(),
                                     std::numeric_limits<int>::max()) == 100 &&
          simulation::criticalChance(std::numeric_limits<int>::min(), true, 0, 0) == 0,
          "critical chance uses integer truncation and clamps extremes");
    check(simulation::damageAmount(10., 8., 1., 1.5, 1., 1., 1., 1., 1., 1.,
                                   false, false, 1.) == 48,
          "base damage composes protection and weakness before rounding");
    check(simulation::damageAmount(10., 8., 2., .5, 2.5, .65, 3., 1.2, 1.1, 1.5,
                                   true, true, 1.25) == 247,
          "damage composes Focus, secondary, variation, critical and berserk modifiers");
    check(simulation::damageAmount(0., 999., 1., 0., 1., 1., 1., 1., 1., 1.,
                                   false, false, 1.) == 1 &&
          simulation::damageAmount(std::numeric_limits<double>::infinity(), 0., 1., 1., 1., 1., 1., 1., 1., 1.,
                                   false, false, 1.) == std::numeric_limits<int>::max(),
          "damage floors at one and saturates non-finite extremes");
    check(simulation::affinityDamageMultiplier("weak", false) == 1.5 &&
          simulation::affinityDamageMultiplier("resist", false) == .5 &&
          simulation::affinityDamageMultiplier("resist", true) == 1. &&
          simulation::affinityDamageMultiplier("normal", false) == 1. &&
          simulation::affinityDamageMultiplier("null", false) == 0. &&
          simulation::affinityDamageMultiplier("repel", false) == 1. &&
          simulation::affinityDamageMultiplier("drain", false) == 1.,
          "affinity multiplier table keeps null, repel and drain control-flow semantics");
    check(simulation::resolveAffinityRule("weak", false, false, false, false) == "weak" &&
          simulation::resolveAffinityRule("weak", true, false, false, false) == "repel" &&
          simulation::resolveAffinityRule("repel", true, true, false, false) == "null",
          "barrier and ward precedence over innate affinity is explicit");
    check(simulation::resolveAffinityRule("resist", false, false, true, true) == "normal" &&
          simulation::resolveAffinityRule("null", false, false, true, true) == "normal" &&
          simulation::resolveAffinityRule("drain", false, false, true, true) == "normal" &&
          simulation::resolveAffinityRule("repel", false, false, true, true) == "repel" &&
          simulation::resolveAffinityRule("null", false, false, true, false) == "null" &&
          simulation::resolveAffinityRule("null", false, true, true, true) == "normal",
          "Pierce bypass scope and ward precedence are covered by affinity table");
    for (int current = int(PressOutcome::Normal); current <= int(PressOutcome::EndPhase); ++current)
        for (int next = int(PressOutcome::Normal); next <= int(PressOutcome::EndPhase); ++next)
            check(simulation::combinePressOutcomes(PressOutcome(current), PressOutcome(next)) ==
                      PressOutcome(std::max(current, next)),
                  "multi-target and multi-hit press outcomes keep the strongest result");
    check(simulation::stageAfterDelta(3, 2) == 4 && simulation::stageAfterDelta(-3, -2) == -4 &&
          simulation::stageAfterDelta(std::numeric_limits<int>::max(), 1) == 4 &&
          simulation::stageAfterDelta(std::numeric_limits<int>::min(), -1) == -4 &&
          std::abs(simulation::stageMultiplier(4) - 1.6) < 1e-12 &&
          std::abs(simulation::stageMultiplier(-4) - .4) < 1e-12,
          "F6 stage prototype clamps both ends safely with established DSP multiplier");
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
