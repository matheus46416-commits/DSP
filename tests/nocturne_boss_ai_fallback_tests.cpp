#include "Core.h"
#include <QCoreApplication>
#include <QDir>
#include <iostream>

static void check(bool ok, const char *message) {
    if (!ok) {
        std::cerr << "FAIL: " << message << '\n';
        std::exit(1);
    }
}

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    dsp::DemonCatalog catalog;
    QString error;
    check(catalog.load(QDir(QStringLiteral(DSP_SOURCE_DIR)).filePath("catalog/demons.json"), &error),
          "active catalog loads");
    const QStringList bosses{"BaalAvatar", "Ahriman", "Noah", "Kagutsuchi"};
    int checked = 0;
    for (const auto &boss : bosses) {
        const auto *definition = catalog.find(boss);
        check(definition != nullptr, "boss appearance exists in active catalog");
        check(!definition->skills.isEmpty(), "boss has locally declared fallback actions");
        dsp::DemonManager manager(catalog);
        manager.limit = 2;
        const auto bossId = manager.summon(boss, {});
        const auto opponentId = manager.summon("Pixie", {});
        check(!bossId.isEmpty() && !opponentId.isEmpty(), "boss and opponent instances can be created");
        manager.instances[bossId].tactic = "free";
        manager.instances[opponentId].tactic = "manual";
        dsp::TeamBattleController battle(manager, catalog, [](quint32) { return 0u; });
        check(battle.start({bossId}, {opponentId}, &error, false, true),
              "boss can enter the common battle controller");
        const auto choice = dsp::CombatAI{}.choose(battle, bossId);
        const auto skill = definition->skillDetails.value(choice.skill).toObject();
        check(choice.skill == "pass" || definition->skillUnlocked(choice.skill, manager.instances[bossId].stats.level),
              "boss fallback uses an unlocked action or pass");
        check(choice.skill == "pass" || manager.instances[bossId].stats.mp >= skill.value("cost").toInt(),
              "boss fallback respects declared MP cost");
        check(choice.skill == "pass" || choice.target == opponentId,
              "single-target boss fallback chooses a living opponent");
        ++checked;
    }
    check(checked == bosses.size(), "all four AISCR-mentioned bosses exercise the safe common fallback");
    return 0;
}
