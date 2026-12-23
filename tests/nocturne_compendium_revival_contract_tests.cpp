#include "Core.h"
#include "SimulationPolicies.h"
#include <QCoreApplication>
#include <QDir>
#include <iostream>

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    auto check = [](bool ok, const char *message) {
        if (!ok) std::cerr << "FAIL: " << message << '\n';
        return ok;
    };
    dsp::DemonCatalog catalog;
    QString error;
    bool ok = check(catalog.load(QDir(QStringLiteral(DSP_SOURCE_DIR)).filePath("catalog/demons.json"), &error),
                    "active catalog loads");
    const auto summonable = dsp::simulation::summonableSpecies(
        {"Pixie", "JackFrost", "Matador", "Thor"}, {"Pixie", "Thor"},
        {"JackFrost", "Thor"}, {"Matador"});
    ok &= check(summonable == QStringList{"Pixie", "Thor"},
                "dead-only species and locked bosses cannot be summoned; living duplicate stays available");
    ok &= check(dsp::simulation::summonableSpecies({"OnlyFallen"}, {}, {"OnlyFallen"}, {}).isEmpty(),
                "defeated-only catalog does not create a new instance");
    const auto *species = catalog.find("JackFrost");
    ok &= check(species != nullptr, "revival fixture exists");
    if (!species) return 1;

    dsp::DemonManager manager(catalog);
    const auto id = manager.summon(species->id, {});
    auto &unit = manager.instances[id];
    const int threshold = unit.experienceForNextLevel(*catalog.find("JackFrost"));
    ok &= check(unit.gainExperience(*species, threshold) == 1, "XP crosses one threshold");
    unit.experience = 37;
    unit.stats.hp = 0;
    unit.stats.mp = std::max(0, unit.stats.mp - 3);
    const int level = unit.stats.level;
    const int levelsGained = unit.levelsGained;
    const int xp = unit.experience;
    const int mp = unit.stats.mp;

    const auto snapshot = manager.json();
    ok &= check(snapshot.size() == 1 && snapshot.first().toObject().value("hp").toInt() == 0,
                "default save snapshot contains defeated member");
    dsp::DemonManager restored(catalog);
    ok &= check(restored.restore(snapshot, &error), "defeated save restores");
    auto fallen = restored.instances.find(id);
    ok &= check(fallen != restored.instances.end() && fallen->stats.hp == 0 &&
                    fallen->levelsGained == levelsGained && fallen->experience == xp,
                "defeat keeps identity and progression after restore");
    ok &= check(!restored.revive("missing", .25, &error), "unknown ID cannot revive");
    ok &= check(!restored.revive(id, 0., &error), "invalid revive rate is rejected");
    ok &= check(restored.revive(id, .25, &error), "valid revive succeeds");
    const auto &revived = restored.instances[id];
    ok &= check(revived.stats.hp > 0 && revived.stats.hp <= revived.maxHp(*species) &&
                    revived.stats.level == level && revived.levelsGained == levelsGained &&
                    revived.experience == xp && revived.stats.mp == mp && revived.revivalPending,
                "revive preserves identity, stats progression, XP, MP and unlock level");
    ok &= check(!restored.revive(id, .25, &error), "living member cannot be revived twice");
    return ok ? 0 : 1;
}
