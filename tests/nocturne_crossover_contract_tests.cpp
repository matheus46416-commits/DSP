#include "Core.h"
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <cstdlib>
#include <iostream>

static void check(bool condition, const char *message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        std::exit(1);
    }
}

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    const QString root = QStringLiteral(DSP_SOURCE_DIR);
    dsp::DemonCatalog catalog;
    QString error;
    check(catalog.load(root + "/catalog/demons.json", &error), "active character catalog loads");

    int unmarked = 0;
    const QDir characters(root + "/catalog/characters");
    for (const auto &file : characters.entryList({"*.json"}, QDir::Files, QDir::Name)) {
        QFile jsonFile(characters.filePath(file));
        check(jsonFile.open(QIODevice::ReadOnly), "character JSON can be read");
        const auto definition = QJsonDocument::fromJson(jsonFile.readAll()).object();
        if (definition.contains("nocturneSource")) continue;
        ++unmarked;
        const auto id = definition.value("id").toString();
        const auto *species = catalog.find(id);
        check(species && species->stats.level > 0 && species->stats.hp > 0 && species->stats.mp > 0,
              "unmarked crossover or local character has shared base stats");
        check(definition.value("affinities").isObject() && definition.value("skillDetails").isObject() &&
                  species->progressionCatalog,
              "unmarked character is loaded through shared affinities, skills and progression contract");
        check(!species->skills.isEmpty(), "unmarked character has a shared skill list");
    }
    check(unmarked > 0, "catalog has characters requiring crossover/source audit");

    dsp::DemonManager manager(catalog);
    manager.limit = 4;
    const auto mario = manager.summon("Mario", {});
    const auto steve = manager.summon("Steve", {});
    const auto pixie = manager.summon("Pixie", {});
    const auto imp = manager.summon("Imp", {});
    check(!mario.isEmpty() && !steve.isEmpty() && !pixie.isEmpty() && !imp.isEmpty(),
          "mixed crossover and Nocturne roster summons through common manager");
    manager.instances[mario].stats.speed = 99;
    manager.instances[mario].tactic = "manual";
    for (const auto &id : {steve, pixie, imp}) manager.instances[id].stats.speed = 1;
    dsp::TeamBattleController battle(manager, catalog, [](quint32) { return 0u; });
    check(battle.start({mario, steve}, {pixie, imp}, &error) && battle.currentActor() == mario,
          "mixed roster enters shared deterministic battle flow");
    const auto moves = battle.manualMoves();
    check(moves.value("physical").contains(pixie) && moves.value("physical").contains(imp),
          "crossover physical action targets Nocturne opponents through common rules");
    const auto action = battle.step(dsp::CombatChoice{"physical", pixie});
    check(action.actor == mario && action.target == pixie && action.skill == "physical",
          "mixed battle accepts the same combat choice contract");
    const int marioHp = manager.instances[mario].stats.hp;
    const auto save = manager.json();
    dsp::DemonManager restored(catalog);
    check(restored.restore(save, &error), "mixed roster instances round-trip through shared save format");
    check(restored.instances.size() == manager.instances.size(),
          "mixed roster save preserves every crossover and Nocturne instance");
    const auto restoredMario = std::find_if(restored.instances.cbegin(), restored.instances.cend(),
        [](const auto &entry) { return entry.species == "Mario"; });
    check(restoredMario != restored.instances.cend() && restoredMario.value().stats.hp == marioHp,
          "crossover HP and identity survive the shared save round trip");
    return 0;
}
