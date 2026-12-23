#include "Core.h"
#include <QCoreApplication>
#include <QDir>
#include <iostream>

using namespace dsp;

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    DemonCatalog catalog;
    QString error;
    const auto path = QStringLiteral(DSP_SOURCE_DIR) + "/catalog/demons.json";
    if (!catalog.load(path, &error)) {
        std::cerr << error.toStdString() << '\n';
        return 1;
    }
    const QStringList removed{"Lucina", "MegaMan", "Mewtwo", "Sandbag", "YoungLink",
                              "Mario8Bit", "Poltergeist", "Eggmobile", "Knuckles",
                              "RougeTheBat", "Tails", "MagmaCube", "Evoker", "Morgana",
                              "StationStaff"};
    for (const auto &id : removed)
        if (catalog.find(id) || catalog.ids().contains(id)) return 2;
    if (!catalog.find("ProtagonistMosca") || catalog.ids().contains("ProtagonistMosca") ||
        catalog.json().size() != catalog.ids().size()) return 8;
    for (const auto &id : {"MasterHand", "Mario", "Sonic", "Marth", "Steve", "Creeper"})
        if (!catalog.find(id)) return 3;

    DemonManager manager(catalog);
    for (const auto &id : removed)
        if (!manager.summon(id, {}, &error).isEmpty()) return 4;
    const auto hero = manager.summon("DemiFiend", {});
    const auto mario = manager.summon("Mario", {});
    if (hero.isEmpty() || mario.isEmpty()) return 5;
    if (!manager.summon("ProtagonistMosca", {}, &error).isEmpty()) return 6;

    // Old saves/checkpoints may still contain retired IDs. They are skipped,
    // while valid identity, XP and levels are retained.
    const QJsonArray oldSnapshot{
        QJsonObject{{"id", "hero1"}, {"species", "DemiFiend"}, {"level", 1}, {"hp", 18}, {"mp", 9}},
        QJsonObject{{"id", "mario"}, {"species", "Mario"}, {"level", 1}, {"hp", 100}, {"mp", 30},
                    {"experience", 240}, {"levelsGained", 1}},
        QJsonObject{{"id", "old1"}, {"species", "Sandbag"}, {"level", 1}, {"hp", 100}},
        QJsonObject{{"id", "old2"}, {"species", "Mewtwo"}, {"level", 1}, {"hp", 100}},
        QJsonObject{{"id", "old3"}, {"species", "ProtagonistMosca"}, {"level", 99}, {"hp", 390}}
    };
    if (!manager.restore(oldSnapshot, &error) || manager.instances.size() != 2 ||
        manager.instances.value("mario").species != "Mario" ||
        manager.instances.value("mario").experience != 240 ||
        manager.instances.value("hero1").species != "DemiFiend") return 7;
    std::cout << "removed IDs rejected; preserved roster: " << catalog.ids().size()
              << "; legacy roster filtered without loss\n";
    return 0;
}
