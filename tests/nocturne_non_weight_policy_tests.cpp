#include "Core.h"
#include <QCoreApplication>
#include <QRandomGenerator>
#include <algorithm>
#include <array>
#include <cstdlib>
#include <iostream>
#include <QDir>

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    int checks = 0;
    auto check = [&](bool condition, const char *message) {
        ++checks;
        if (!condition) std::cerr << "FAIL: " << message << '\n';
        return condition;
    };
    bool ok = true;
    ok &= check(dsp::weightedChoiceIndex({}, 0) == -1, "empty candidate set falls back");
    ok &= check(dsp::weightedChoiceIndex({0, -2, 0}, 7) == -1, "nonpositive weights reject all candidates");
    ok &= check(dsp::weightedChoiceIndex({1, 3, 0}, 0) == 0 &&
                dsp::weightedChoiceIndex({1, 3, 0}, 1) == 1 &&
                dsp::weightedChoiceIndex({1, 3, 0}, 3) == 1 &&
                dsp::weightedChoiceIndex({1, 3, 0}, 4) == 0,
                "weighted boundaries wrap only after total weight");
    ok &= check(dsp::weightedChoiceIndex({2, 2}, 0) == 0 &&
                dsp::weightedChoiceIndex({2, 2}, 2) == 1,
                "duplicate positions remain separately addressable");

    QRandomGenerator random(0xA17u);
    constexpr int samples = 120000;
    std::array<int, 3> counts{};
    for (int i = 0; i < samples; ++i) {
        const int selected = dsp::weightedChoiceIndex({1, 3, 0}, random.bounded(4u));
        if (selected >= 0 && selected < int(counts.size())) ++counts[size_t(selected)];
    }
    const double expectedFirst = samples * .25;
    const double expectedSecond = samples * .75;
    ok &= check(std::abs(counts[0] - expectedFirst) <= 700 &&
                std::abs(counts[1] - expectedSecond) <= 700 && counts[2] == 0,
                "seeded relative weight sample is proportional and excludes zero weight");

    dsp::DemonCatalog catalog;
    QString error;
    ok &= check(catalog.load(QDir(QStringLiteral(DSP_SOURCE_DIR)).filePath("catalog/demons.json"), &error),
                "active battle catalog loads");
    if (catalog.find("JackFrost") && catalog.find("Pixie")) {
        dsp::DemonManager manager(catalog);
        const auto actor = manager.summon("JackFrost", {});
        const auto foe = manager.summon("Pixie", {});
        manager.instances[actor].tactic = "attack";
        manager.instances[actor].stats.level = 99;
        manager.instances[actor].stats.mp = 0;
        manager.instances[foe].tactic = "attack";
        dsp::TeamBattleController battle(manager, catalog, [](quint32) { return 0u; });
        ok &= check(battle.start({actor}, {foe}, &error), "AI contract battle starts");
        dsp::CombatAI ai;
        const auto missingActor = ai.choose(battle, QStringLiteral("missing-instance"));
        ok &= check(missingActor.skill == "pass" && missingActor.target == "missing-instance",
                    "AI falls back safely when the actor is not in either battle team");
        const auto chosen = ai.choose(battle, actor);
        const auto repeated = ai.choose(battle, actor);
        ok &= check(chosen.skill == repeated.skill && chosen.target == repeated.target,
                    "injected bounded RNG makes the AI choice repeatable");
        ok &= check(chosen.skill != "bufu" && chosen.skill != "mabufu",
                    "AI excludes unaffordable elemental skills at zero MP");
        ok &= check(chosen.skill == "pass" || chosen.target == foe,
                    "AI attack fallback does not target allies");

        dsp::DemonManager attackManager(catalog);
        const auto supportActor = attackManager.summon("Pixie", {});
        const auto attackTarget = attackManager.summon("JackFrost", {});
        attackManager.instances[supportActor].tactic = "attack";
        attackManager.instances[supportActor].stats.level = 99;
        dsp::TeamBattleController attackBattle(attackManager, catalog, [](quint32) { return 0u; });
        ok &= check(attackBattle.start({supportActor}, {attackTarget}, &error),
                    "attack-tactic battle starts");
        const auto attackOnly = ai.choose(attackBattle, supportActor);
        ok &= check(attackOnly.skill != "dia",
                    "attack tactic rejects healing actions even when support skill is unlocked");

        dsp::DemonManager enemyManager(catalog);
        const auto player = enemyManager.summon("JackFrost", {});
        const auto enemy = enemyManager.summon("Pixie", {});
        enemyManager.instances[enemy].stats.level = 99;
        enemyManager.instances[enemy].stats.hp = std::max(1,
            enemyManager.instances[enemy].maxHp(*catalog.find("Pixie")) / 5);
        quint32 enemyRngState = 0xC0FFEEu;
        dsp::TeamBattleController enemyBattle(enemyManager, catalog, [&enemyRngState](quint32 bound) {
            enemyRngState = enemyRngState * 1664525u + 1013904223u;
            return bound > 1 ? enemyRngState % bound : 0u;
        });
        ok &= check(enemyBattle.start({player}, {enemy}, &error),
                    "common-enemy AI battle starts");
        const auto enemyChoice = ai.choose(enemyBattle, enemy);
        ok &= check(!enemyChoice.skill.isEmpty() && enemyChoice.skill != "pass" &&
                    enemyChoice.target == player,
                    "common enemy chooses an affordable action against a living opponent");
        const auto *enemyDefinition = catalog.find("Pixie");
        ok &= check(enemyDefinition &&
                    (enemyChoice.skill == "physical" || enemyDefinition->skillUnlocked(enemyChoice.skill, 99)),
                    "common-enemy choice comes from its own unlocked repertoire");
        int healingChoices = enemyChoice.skill == "dia" && enemyChoice.target == enemy ? 1 : 0;
        constexpr int roleSamples = 128;
        for (int i = 1; i < roleSamples; ++i) {
            const auto choice = ai.choose(enemyBattle, enemy);
            if (choice.skill == "dia" && choice.target == enemy)
                ++healingChoices;
        }
        ok &= check(healingChoices > 0,
                    "common enemy includes affordable self-heal in weighted choices at critical HP");
    } else {
        ok = false;
    }
    if (ok) std::cout << checks << " checks passed; fixed seed " << 0xA17u
                      << ", samples " << samples << '\n';
    return ok ? 0 : 1;
}
