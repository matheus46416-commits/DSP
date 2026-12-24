#include "Core.h"
#include <QCoreApplication>
#include <QFile>
#include <QJsonDocument>
#include <QTemporaryDir>
#include <QDir>
#include <cstdlib>
#include <cstdio>

static void check(bool ok, const char *message) {
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", message);
        std::exit(1);
    }
}
static void writeCatalog(const QString &path, const QJsonObject &definition) {
    QFile file(path);
    check(file.open(QIODevice::WriteOnly | QIODevice::Truncate), "open temporary catalog");
    check(file.write(QJsonDocument(QJsonObject{
        {"maxLevel", 99}, {"demons", QJsonArray{definition}}
    }).toJson()) > 0, "write temporary catalog");
}

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    QFile source(QStringLiteral(DSP_SOURCE_DIR) + "/catalog/characters/Blob.json");
    check(source.open(QIODevice::ReadOnly), "open source definition");
    const auto parsed = QJsonDocument::fromJson(source.readAll());
    check(parsed.isObject(), "parse source definition");
    QTemporaryDir temp;
    check(temp.isValid(), "create temporary directory");
    check(QDir().mkpath(temp.filePath("catalog")), "create temporary catalog directory");
    const auto path = temp.filePath("catalog/catalog.json");
    check(QDir().mkpath(temp.filePath("models/Nocturne")), "create temporary model directory");
    check(QFile::copy(QStringLiteral(DSP_SOURCE_DIR) + "/models/Nocturne/Blob.glb",
                      temp.filePath("models/Nocturne/Blob.glb")), "copy GLB required by loader audit");
    auto definition = parsed.object();
    auto details = definition["skillDetails"].toObject();

    details["last resort"] = QJsonObject{
        {"effect", "passive"}, {"nocturneUnsupported", true}, {"cost", 0}
    };
    definition["skillDetails"] = details;
    writeCatalog(path, definition);
    dsp::DemonCatalog catalog;
    QString error;
    check(catalog.load(path, &error), "unsupported passive remains a valid catalog exception");

    details["marin karin"] = QJsonObject{
        {"effect", "status"}, {"status", "charm"}, {"target", "enemy"},
        {"chance", 60}, {"cost", 5}, {"nocturneUnsupported", true}
    };
    definition["skillDetails"] = details;
    writeCatalog(path, definition);
    check(!catalog.load(path, &error) && error.contains("nocturneUnsupported"),
          "unsupported active skill is rejected with a diagnostic");
    check(catalog.find("Blob") != nullptr,
          "rejected definition does not discard the previously loaded catalog");
    dsp::DemonCatalog production;
    check(production.load(QStringLiteral(DSP_SOURCE_DIR) + "/catalog/demons.json", &error),
          "production character catalog loads with Watchful implemented");
    const QSet<QString> affinityPassives{
        "anti-phys", "anti-fire", "anti-ice", "anti-elec", "anti-force",
        "anti-light", "anti-dark", "anti-curse", "anti-mind", "anti-nerve",
        "null phys", "null fire", "null ice", "null elec", "null force",
        "null light", "null dark", "null curse", "null mind", "null nerve",
        "phys drain", "fire drain", "ice drain", "elec drain", "force drain",
        "phys repel", "fire repel", "ice repel", "elec repel", "force repel"
    };
    int affinityPassiveCount = 0;
    for (const auto &id : production.ids()) {
        const auto *profile = production.find(id);
        for (const auto &name : affinityPassives) {
            const auto detail = profile->skillDetails.value(name).toObject();
            if (detail.isEmpty()) continue;
            ++affinityPassiveCount;
            check(detail["effect"] == "passive" &&
                  !detail["nocturneUnsupported"].toBool(),
                  "supported affinity passive is executable in its catalog profile");
        }
    }
    check(affinityPassiveCount == 54,
          "all 54 surviving affinity-passive declarations are executable");
    for (const auto &id : {QStringLiteral("Beelzebub"), QStringLiteral("KoppaTengu"),
                           QStringLiteral("Horus"), QStringLiteral("Pulukishi")}) {
        const auto *species = production.find(id);
        check(species && species->skillUnlocked("watchful", 99) &&
              species->skillDetails.value("watchful").toObject()["effect"].toString() == "passive" &&
              !species->skillDetails.value("watchful").toObject()["nocturneUnsupported"].toBool(),
              "Watchful is an executable passive on each surviving catalog profile");
    }
    for (const auto &id : {QStringLiteral("Dakini"), QStringLiteral("Baihu"),
                           QStringLiteral("Zhuque"), QStringLiteral("AraMitama"),
                           QStringLiteral("Angel")}) {
        const auto *species = production.find(id);
        check(species && species->skillUnlocked("life aid", 99) &&
              species->skillDetails.value("life aid").toObject()["effect"].toString() == "passive" &&
              !species->skillDetails.value("life aid").toObject()["nocturneUnsupported"].toBool(),
              "Life Aid is an executable passive on each surviving catalog profile");
    }
    for (const auto &id : {QStringLiteral("Scathach"), QStringLiteral("Futomimi"),
                           QStringLiteral("KarasuTengu"), QStringLiteral("Valkyrie"),
                           QStringLiteral("Baihu"), QStringLiteral("Atavaka"),
                           QStringLiteral("Zouchouten"), QStringLiteral("Ongkhot")}) {
        const auto *species = production.find(id);
        check(species && species->skillUnlocked("might", 99) &&
              !species->skillDetails.value("might").toObject()["nocturneUnsupported"].toBool(),
              "Might metadata enables the tested basic attack passive");
    }
    for (const auto &id : {QStringLiteral("YomotsuShikome"), QStringLiteral("NagaRaja"),
                           QStringLiteral("Senri"), QStringLiteral("Uriel"),
                           QStringLiteral("Arahabaki"), QStringLiteral("Naga"),
                           QStringLiteral("Albion")}) {
        const auto *species = production.find(id);
        check(species && species->skillUnlocked("drain attack", 99) &&
              species->skillDetails.value("drain attack").toObject()["effect"].toString() == "passive" &&
              !species->skillDetails.value("drain attack").toObject()["nocturneUnsupported"].toBool(),
              "Drain Attack is executable on all surviving catalog profiles that declare it");
    }
    const auto *dante = production.find("Dante");
    check(dante && dante->skillUnlocked("never yield", 99) &&
          dante->skillDetails.value("never yield").toObject()["effect"].toString() == "passive" &&
          !dante->skillDetails.value("never yield").toObject()["nocturneUnsupported"].toBool(),
          "Dante's documented Never Yield passive is executable through the one-use survival rule");
    check(dante && dante->skillUnlocked("stinger", 99) &&
          dante->skillDetails.value("stinger").toObject()["effect"] == "damage" &&
          dante->skillDetails.value("stinger").toObject()["element"] == "almighty" &&
          dante->skillDetails.value("stinger").toObject()["hpPercent"] == 12 &&
          dante->skillDetails.value("stinger").toObject()["deathIgnoresAffinity"].toBool(),
          "Stinger is an Almighty physical attack with the documented HP cost and fatal special case");
    check(dante && dante->skillDetails.value("holy star").toObject()["effect"] == "clearNegative" &&
          dante->skillDetails.value("holy star").toObject()["target"] == "allies" &&
          dante->skillDetails.value("provoke").toObject()["effect"] == "stage" &&
          dante->skillDetails.value("provoke").toObject()["provoke"].toBool(),
          "Dante's Holy Star and Provoke expose their documented support/debuff roles");
    check(dante && dante->skillDetails.value("son's oath").toObject()["effect"] == "passive" &&
          !dante->skillDetails.value("son's oath").toObject()["nocturneUnsupported"].toBool(),
          "Son's Oath is an executable physical damage passive");
    const auto *matador = production.find("Matador");
    const auto redCapote = matador ? matador->skillDetails.value("red capote").toObject() : QJsonObject{};
    check(matador && redCapote["effect"] == "stage" && redCapote["target"] == "self" &&
          redCapote["stage"] == "evasion" && redCapote["delta"] == 4 &&
          !redCapote["nocturneUnsupported"].toBool(),
          "Matador's documented Red Capote reapplies a capped personal evasion boost");
    for (const auto &name : {QStringLiteral("me patra"), QStringLiteral("mutudi"),
                             QStringLiteral("paraladi"), QStringLiteral("posumudi")}) {
        int implementedProfiles = 0;
        for (const auto &id : production.ids()) {
            const auto *species = production.find(id);
            const auto detail = species ? species->skillDetails.value(name).toObject() : QJsonObject{};
            if (!detail.isEmpty()) {
                ++implementedProfiles;
                check(detail["effect"] == "cleanse" && !detail["nocturneUnsupported"].toBool(),
                      "documented single/group ailment cure has a live cleanse handler");
            }
        }
        check(implementedProfiles > 0, "each sourced ailment cure has active catalog declarations");
    }
    int prayerProfiles = 0;
    for (const auto &id : production.ids()) {
        const auto *species = production.find(id);
        const auto detail = species ? species->skillDetails.value("prayer").toObject() : QJsonObject{};
        if (detail.isEmpty()) continue;
        ++prayerProfiles;
        check(detail["effect"] == "heal" && detail["heal"].toDouble() >= 1. &&
              detail["restoreMp"].toDouble() >= 1. && detail["cleansesAll"].toBool(),
              "Prayer catalog entry combines full HP/MP healing with ailment removal");
    }
    check(prayerProfiles == 5, "Prayer is implemented for all five surviving declarations");
    for (const auto &id : {QStringLiteral("Scathach"), QStringLiteral("BeidouXingjun"),
                           QStringLiteral("Bishamonten"), QStringLiteral("Parvati"),
                           QStringLiteral("CuChulainn"), QStringLiteral("Virtue")}) {
        const auto *species = production.find(id);
        const auto detail = species ? species->skillDetails.value("thunderclap").toObject() : QJsonObject{};
        check(species && detail["effect"] == "damage" && detail["element"] == "light" &&
              detail["target"] == "enemy" && detail["hpDamagePercent"] == 50 &&
              detail["baseAccuracy"] == 85 && !detail["nocturneUnsupported"].toBool(),
              "Thunderclap is a single-target Expel attack for half of current HP");
    }
    int recarmdraProfiles = 0;
    for (const auto &id : production.ids()) {
        const auto *species = production.find(id);
        const auto detail = species ? species->skillDetails.value("recarmdra").toObject() : QJsonObject{};
        if (detail.isEmpty()) continue;
        ++recarmdraProfiles;
        check(detail["effect"] == "heal" && detail["target"] == "allies" &&
              detail["heal"].toDouble() == 1. && detail["restoreMp"].toDouble() == 1. &&
              detail["sacrifice"].toBool() && !detail["nocturneUnsupported"].toBool(),
              "Recarmdra restores the whole living team and sacrifices its user");
    }
    check(recarmdraProfiles == 4, "all four surviving Recarmdra profiles use the active handler");
    const auto *trumpeter = production.find("Trumpeter");
    const auto holyMelody = trumpeter ? trumpeter->skillDetails.value("holy melody").toObject() : QJsonObject{};
    const auto evilMelody = trumpeter ? trumpeter->skillDetails.value("evil melody").toObject() : QJsonObject{};
    check(trumpeter && holyMelody["effect"] == "heal" && holyMelody["target"] == "lowest" &&
          holyMelody["restoreMp"].toDouble() == 1. && evilMelody["effect"] == "death" &&
          evilMelody["target"] == "lowest" && evilMelody["deathChance"] == 100,
          "Trumpeter's melodies are live skills targeting the lowest current HP percentage");
    for (const auto &id : {QStringLiteral("Metatron"), QStringLiteral("BeidouXingjun"),
                           QStringLiteral("Raphael"), QStringLiteral("Throne"),
                           QStringLiteral("Vishnu"), QStringLiteral("Mitra")}) {
        const auto *species = production.find(id);
        const auto detail = species ? species->skillDetails.value("holy wrath").toObject() : QJsonObject{};
        check(species && detail["effect"] == "damage" && detail["element"] == "light" &&
              detail["target"] == "enemies" && detail["hpDamagePercent"] == 50 &&
              !detail["nocturneUnsupported"].toBool(),
              "Holy Wrath is a usable all-target current-HP Expel percentage attack");
    }
    const auto *amaterasu = production.find("Amaterasu");
    const auto godlyLight = amaterasu ? amaterasu->skillDetails.value("godly light").toObject() : QJsonObject{};
    check(amaterasu && godlyLight["effect"] == "damage" && godlyLight["element"] == "light" &&
          godlyLight["target"] == "enemies" && godlyLight["baseAccuracy"] == 50 &&
          godlyLight["hpDamagePercent"] == 80 && !godlyLight["nocturneUnsupported"].toBool(),
          "Godly Light uses its documented 50 percent accuracy and 80 percent current-HP damage");
    for (const auto &id : {QStringLiteral("Baphomet"), QStringLiteral("Mothman"),
                           QStringLiteral("Kaiwan"), QStringLiteral("Incubus"),
                           QStringLiteral("Gogmagog")}) {
        const auto *species = production.find(id);
        const auto detail = species ? species->skillDetails.value("evil gaze").toObject() : QJsonObject{};
        check(species && detail["effect"] == "damage" && detail["element"] == "curse" &&
              detail["leaveHp"] == 1 && !detail["nocturneUnsupported"].toBool(),
              "Evil Gaze is a low-accuracy curse attack that leaves a successful target at one HP");
    }
    for (const auto &id : {QStringLiteral("Principality"), QStringLiteral("PaleRider"),
                           QStringLiteral("Flaemis"), QStringLiteral("Bicorn"),
                           QStringLiteral("AraMitama")}) {
        const auto *species = production.find(id);
        if (!species || !species->skillDetails.value("bright might").toObject()
                            ["nocturneUnsupported"].toBool())
            std::fprintf(stderr, "Bright Might metadata mismatch: %s\n", qPrintable(id));
        check(species && species->skillDetails.value("bright might").toObject()
                  ["nocturneUnsupported"].toBool(),
              "Bright Might stays explicitly unsupported without Kagutsuchi state");
    }
    for (const auto &id : {QStringLiteral("TakeMinakata"), QStringLiteral("PaleRider"),
                           QStringLiteral("JackFrost"), QStringLiteral("Power"),
                           QStringLiteral("Eligor")}) {
        const auto *species = production.find(id);
        check(species && species->skillDetails.value("dark might").toObject()
                  ["nocturneUnsupported"].toBool(),
              "Dark Might stays explicitly unsupported without Kagutsuchi state");
    }
    const QList<QPair<QString, QStringList>> boosts{
        {"fire boost", {"Orthrus", "NigiMitama", "Chimera", "Berith", "Bishamonten"}},
        {"ice boost", {"Hresvelgr", "Atropos", "Nue", "Xuanwu", "NigiMitama", "Quetzalcoatl"}},
        {"elec boost", {"Gabriel", "Raiju", "Yurlungur", "Atropos", "NigiMitama", "Beelzebub"}},
        {"force boost", {"KuramaTengu", "Atropos", "Pulukishi", "Jinn", "Yatagarasu", "NigiMitama", "Sarasvati"}}
    };
    for (const auto &entry : boosts) {
        for (const auto &id : entry.second) {
            const auto *species = production.find(id);
            check(species && species->skillUnlocked(entry.first, 99) &&
                  !species->skillDetails.value(entry.first).toObject()["nocturneUnsupported"].toBool(),
                  "elemental Boost is enabled for every declared catalog profile");
        }
    }
    const QStringList maxResourcePassives{"life bonus", "life gain", "life surge",
                                          "mana bonus", "mana gain", "mana surge"};
    for (const auto &id : production.ids()) {
        const auto *species = production.find(id);
        for (const auto &skill : maxResourcePassives) {
            if (!species->skillDetails.contains(skill)) continue;
            check(!species->skillDetails.value(skill).toObject()["nocturneUnsupported"].toBool(),
                  "HP/MP maximum passives are enabled on all declaring catalog profiles");
        }
        if (species->skillDetails.contains("endure"))
            check(!species->skillDetails.value("endure").toObject()["nocturneUnsupported"].toBool(),
                  "Endure is executable on each profile that declares it");
        if (species->skillDetails.contains("attack all"))
            check(!species->skillDetails.value("attack all").toObject()["nocturneUnsupported"].toBool(),
                  "Attack All is executable on each profile that declares it");
        if (species->skillDetails.contains("mana aid"))
            check(!species->skillDetails.value("mana aid").toObject()["nocturneUnsupported"].toBool(),
                  "Mana Aid is executable on each profile that declares it");
        for (const auto &skill : {QStringLiteral("counter"), QStringLiteral("retaliate"),
                                  QStringLiteral("avenge")})
            if (species->skillDetails.contains(skill))
                check(!species->skillDetails.value(skill).toObject()["nocturneUnsupported"].toBool(),
                      "counterattack passives are executable on each declaring profile");
    }
    return 0;
}
