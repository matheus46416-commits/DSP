#include "Core.h"
#include <QCoreApplication>
#include <cstdlib>
#include <iostream>

static void check(bool ok, const char *label) {
    if (!ok) {
        std::cerr << label << '\n';
        std::exit(1);
    }
}

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    dsp::DemonCatalog catalog;
    check(catalog.load(QStringLiteral(JACKFROST_SOURCE_DIR) + "/catalog/demons.json"), "load");
    check(catalog.find("JackFrost") && catalog.find("Steve") &&
          catalog.find("Alice") && catalog.find("Zombieman") &&
          !catalog.find("Shadow") && !catalog.find("ShadowSMT"), "catalog roster");
    // Exercise progression and serialization independently for every active ID.
    for (const auto &speciesId : catalog.ids()) {
        const auto *species = catalog.find(speciesId);
        if (!species || species->id != speciesId) {
            std::cerr << "Species lookup: " << qPrintable(speciesId) << '\n';
            return 1;
        }
        dsp::DemonManager single(catalog), roundTrip(catalog);
        const auto id = single.summon(speciesId, QPoint(12,34));
        if (id.isEmpty()) {
            std::cerr << "Summon: " << qPrintable(speciesId) << '\n';
            return 1;
        }
        auto &unit = single.instances[id];
        const int initialLevel = unit.stats.level;
        const bool initialValid = initialLevel == species->stats.level &&
            unit.stats.hp == unit.maxHp(*species) && unit.stats.mp == unit.maxMp(*species);
        int gains = 0;
        while (gains < 99 && unit.gainLevel(*species)) ++gains;
        const bool valid = initialValid && unit.stats.level == initialLevel + species->gainLimit() &&
            gains == species->gainLimit() && !unit.gainLevel(*species) &&
            roundTrip.restore(single.json()) && roundTrip.instances.contains(id) &&
            roundTrip.instances.value(id).species == speciesId &&
            roundTrip.instances.value(id).stats.level == unit.stats.level &&
            roundTrip.instances.value(id).position == QPoint(12,34);
        if (!valid) {
            std::cerr << "Progression/round trip: " << qPrintable(speciesId) << '\n';
            return 1;
        }
    }
    dsp::DemonManager manager(catalog);
    const auto jack = manager.summon("JackFrost", {});
    const auto steve = manager.summon("Steve", {});
    auto &frost = manager.instances[jack];
    auto &miner = manager.instances[steve];
    const auto &frostSpecies = *catalog.find("JackFrost");
    const auto &steveSpecies = *catalog.find("Steve");
    check(frost.stats.level == frostSpecies.stats.level && frost.stats.hp == frostSpecies.stats.hp &&
          frost.stats.mp == frostSpecies.stats.mp, "base stats");
    if (frostSpecies.stats.level == 7)
        check(frost.stats.hp == 78 && frost.stats.mp == 45 && frostSpecies.unlockLevels.value("mabufu") == 8, "Nocturne Jack Frost profile");
    check(miner.stats.level == 1 && steveSpecies.gearVisual(1).isEmpty(), "Steve base visual");
    check(steveSpecies.gearVisual(5)["model"].toString().endsWith("/gear-05/steve.dae") &&
          steveSpecies.gearVisual(10)["model"].toString().endsWith("/gear-10/steve.dae"), "gear visual thresholds");
    check(!frostSpecies.skillUnlocked("mabufu", frost.stats.level), "locked at summon");
    frost.tactic = "manual";
    miner.stats.speed = 1;
    dsp::TeamBattleController battle(manager, catalog, [](quint32) { return 0; });
    check(battle.start({jack}, {steve}) && battle.manualMoves().contains("bufu") &&
          !battle.manualMoves().contains("mabufu"), "manual unlock filter");
    battle.cancel();
    while (!frostSpecies.skillUnlocked("mabufu", frost.stats.level))
        check(frost.gainLevel(frostSpecies), "level up");
    check(battle.start({jack}, {steve}) && battle.manualMoves().contains("mabufu") &&
          !battle.manualMoves().contains("dark might"), "unlock after level gain");
    battle.cancel();
    for (int i = 0; i < 9; ++i)
        check(miner.gainLevel(steveSpecies), "Steve equipment levels");
    check(miner.stats.attack == steveSpecies.stats.attack + 3 + 2 &&
          miner.stats.speed == steveSpecies.stats.speed + 3 + 2, "cumulative gear");
    while (miner.gainLevel(steveSpecies)) {}
    check(miner.stats.level == 99 && miner.levelsGained == 98, "cap");
    dsp::DemonManager restored(catalog);
    check(restored.restore(manager.json()) && restored.instances[steve].stats.level == 99 &&
          restored.instances[steve].stats.attack == miner.stats.attack, "restore from gained levels");
    std::cout << "Progression checks passed\n";
}
