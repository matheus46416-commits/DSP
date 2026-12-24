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
    dsp::DemonSpecies passiveFixture;
    passiveFixture.id = "PassiveFixture";
    passiveFixture.stats.level = 1;
    passiveFixture.stats.hp = 101;
    passiveFixture.stats.mp = 51;
    passiveFixture.skills = {"life bonus", "life gain", "mana bonus"};
    passiveFixture.unlockLevels = {{"life bonus", 1}, {"life gain", 2}, {"mana bonus", 2}};
    dsp::DemonInstance passiveUnit;
    passiveUnit.species = passiveFixture.id;
    passiveUnit.stats = passiveFixture.stats;
    check(passiveUnit.maxHp(passiveFixture) == 111 && passiveUnit.maxMp(passiveFixture) == 51,
          "Life Bonus changes the effective maximum without changing HP growth model");
    passiveUnit.stats.hp = passiveUnit.maxHp(passiveFixture);
    const int hpAtFirstTier = passiveUnit.maxHp(passiveFixture);
    const bool tierLevelUp = passiveUnit.gainLevel(passiveFixture);
    if (!tierLevelUp || passiveUnit.maxHp(passiveFixture) <= hpAtFirstTier ||
        passiveUnit.stats.hp != passiveUnit.maxHp(passiveFixture) || passiveUnit.maxMp(passiveFixture) != 58)
        std::cerr << "tiers: levelUp=" << tierLevelUp << " hp=" << passiveUnit.stats.hp
                  << '/' << passiveUnit.maxHp(passiveFixture) << " old=" << hpAtFirstTier
                  << " mp=" << passiveUnit.maxMp(passiveFixture) << '\n';
    check(tierLevelUp && passiveUnit.maxHp(passiveFixture) > hpAtFirstTier &&
          passiveUnit.stats.hp == passiveUnit.maxHp(passiveFixture) && passiveUnit.maxMp(passiveFixture) == 58,
          "unlocking higher HP/MP passive tiers recalculates current and maximum resources");
    const auto *demiFiend = catalog.find("DemiFiend");
    check(demiFiend && !demiFiend->skillUnlocked("pierce", 79) &&
          demiFiend->skillUnlocked("pierce", 80) &&
          demiFiend->skillDetails.value("pierce").toObject().value("effect").toString() == "passive",
          "DSP unlocks late-game Pierce without Magatama");
    check(demiFiend && demiFiend->stats.level == 1 && demiFiend->stats.hp == 30 &&
          demiFiend->stats.mp == 12 && demiFiend->stats.defense == 4 && demiFiend->stats.magic == 3,
          "Demi-Fiend starts at level 1 with 30 HP and 12 MP from documented Vitality/Magic formulas");
    if (demiFiend) {
        dsp::DemonManager protagonistGrowth(catalog);
        const auto hero = protagonistGrowth.summon("DemiFiend", {});
        auto &unit = protagonistGrowth.instances[hero];
        bool sequence = !hero.isEmpty() && unit.stats.level == 1 && unit.stats.hp == 30 && unit.stats.mp == 12;
        sequence = sequence && unit.gainLevel(*demiFiend) && unit.stats.level == 2 &&
            unit.stats.hp == 36 && unit.stats.mp == 15;
        sequence = sequence && unit.gainLevel(*demiFiend) && unit.stats.level == 3 &&
            unit.stats.hp == 48 && unit.stats.mp == 18;
        sequence = sequence && unit.gainLevel(*demiFiend) && unit.stats.level == 4 &&
            unit.stats.hp == 54 && unit.stats.mp == 24;
        check(sequence, "Demi-Fiend level growth follows HP=6(level+vit) and MP=3(level+magic)");
    }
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
    // Targeted gameplay regression uses a stable fixture, independent of edits.
    check(catalog.load(QStringLiteral(JACKFROST_SOURCE_DIR) + "/catalog/logic-test-fixture.json"), "logic fixture");
    dsp::DemonManager manager(catalog);
    const auto jack = manager.summon("JackFrost", {});
    const auto steve = manager.summon("Steve", {});
    auto &frost = manager.instances[jack];
    auto &miner = manager.instances[steve];
    const auto &frostSpecies = *catalog.find("JackFrost");
    const auto &steveSpecies = *catalog.find("Steve");
    check(frost.stats.level == frostSpecies.stats.level && frost.stats.hp == frostSpecies.stats.hp &&
          frost.stats.mp == frostSpecies.stats.mp, "base stats");
    dsp::DemonManager xpManager(catalog), xpRoundTrip(catalog);
    const auto xpId = xpManager.summon("JackFrost", {});
    auto &xpFrost = xpManager.instances[xpId];
    xpFrost.playerOwned = false;
    const int firstThreshold = xpFrost.experienceForNextLevel(frostSpecies);
    check(xpFrost.gainExperience(frostSpecies, firstThreshold - 1) == 0 &&
          xpFrost.stats.level == frostSpecies.stats.level && xpFrost.experience == firstThreshold - 1,
          "experience below level threshold");
    dsp::DemonManager partialRoundTrip(catalog);
    check(partialRoundTrip.restore(xpManager.json()) &&
          partialRoundTrip.instances.value(xpId).experience == firstThreshold - 1 &&
          !partialRoundTrip.instances.value(xpId).playerOwned,
          "partial experience and ownership round trip");
    const auto fallenId = xpManager.summon("JackFrost", {});
    auto &fallenXp = xpManager.instances[fallenId];
    check(fallenXp.gainExperience(frostSpecies, fallenXp.experienceForNextLevel(frostSpecies)) == 1,
          "fallen save fixture levels through experience");
    fallenXp.experience = 23;
    fallenXp.stats.hp = 0;
    dsp::DemonManager fallenRoundTrip(catalog);
    check(fallenRoundTrip.restore(xpManager.json()) &&
          fallenRoundTrip.instances.value(fallenId).stats.hp == 0 &&
          fallenRoundTrip.instances.value(fallenId).levelsGained == fallenXp.levelsGained &&
          fallenRoundTrip.instances.value(fallenId).experience == 23,
          "fallen save preserves level and partial experience");
    auto legacySnapshot = xpManager.json();
    for (int i = 0; i < legacySnapshot.size(); ++i) {
        auto oldUnit = legacySnapshot[i].toObject();
        oldUnit.remove("experience");
        legacySnapshot[i] = oldUnit;
    }
    dsp::DemonManager legacyRestore(catalog);
    check(legacyRestore.restore(legacySnapshot) &&
          legacyRestore.instances.value(fallenId).levelsGained == fallenXp.levelsGained &&
          legacyRestore.instances.value(fallenId).experience == 0,
          "legacy save defaults XP without losing levels");
    check(xpFrost.gainExperience(frostSpecies, 1) == 1 &&
          xpFrost.stats.level == frostSpecies.stats.level + 1 && xpFrost.experience == 0,
          "experience crosses level threshold");
    for (int level = 0; level < 99 && !frostSpecies.skillUnlocked("mabufu", xpFrost.stats.level); ++level)
        check(xpFrost.gainExperience(frostSpecies, xpFrost.experienceForNextLevel(frostSpecies)) > 0,
              "experience advances toward skill unlock");
    check(frostSpecies.skillUnlocked("mabufu", xpFrost.stats.level),
          "experience level unlocks catalog skill");
    check(xpFrost.gainExperience(frostSpecies, -100) == 0 && xpFrost.experience == 0,
          "negative experience ignored");
    const int multiLevels = xpFrost.gainExperience(frostSpecies, 10000000);
    check(multiLevels > 1 && xpFrost.stats.level == 99 && xpFrost.experience == 0 &&
          xpFrost.gainExperience(frostSpecies, 500) == 0,
          "large reward reaches cap without retaining spendable XP");
    check(frostSpecies.skillUnlocked("mabufu", xpFrost.stats.level) &&
          frostSpecies.skillUnlocked("ice breath", xpFrost.stats.level) &&
          frostSpecies.skillUnlocked("bufudyne", xpFrost.stats.level),
          "multi-level experience crosses every intervening skill unlock");
    check(xpRoundTrip.restore(xpManager.json()) &&
          xpRoundTrip.instances.value(xpId).experience == xpFrost.experience,
          "experience round trip");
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
    check(miner.stats.attack == steveSpecies.stats.attack + 3 &&
          miner.stats.speed == steveSpecies.stats.speed + 3,
          "gear bonuses stack with the one-point demon growth policy");
    while (miner.gainLevel(steveSpecies)) {}
    check(miner.stats.level == 99 && miner.levelsGained == 98, "cap");
    dsp::DemonManager restored(catalog);
    check(restored.restore(manager.json()) && restored.instances[steve].stats.level == 99 &&
          restored.instances[steve].stats.attack == miner.stats.attack, "restore from gained levels");
    std::cout << "Progression checks passed\n";
}
