#include "SimulationPolicies.h"
#include <QCoreApplication>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <cstdio>
#include <cstdlib>

using namespace dsp;
static void check(bool ok, const char *message) {
    if (!ok) { std::fprintf(stderr, "FAIL: %s\n", message); std::exit(1); }
}

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    const QString root = QStringLiteral(DSP_PROFILE_SOURCE_DIR);
    DemonCatalog catalog;
    QString error;
    check(catalog.load(root + "/catalog/demons.json", &error), "production catalog validates profile coverage");
    QFile file(root + "/catalog/crossover-encounter-profiles.json");
    check(file.open(QIODevice::ReadOnly), "crossover encounter profile file opens");
    const auto profile = QJsonDocument::fromJson(file.readAll()).object();
    check(profile.value("version").toInt() == 1 && !profile.value("policy").toString().isEmpty(),
          "profile policy and version are explicit");
    const auto stages = profile.value("stageBands").toObject();
    const auto roles = profile.value("excludedRoles").toObject();
    const auto unresolved = profile.value("unresolvedProvenance").toArray();
    QSet<QString> claimed;
    int encounterProfiles = 0;
    for (auto it = stages.begin(); it != stages.end(); ++it) {
        bool stageOk = false;
        const int stage = it.key().toInt(&stageOk);
        check(stageOk && stage >= 1 && stage <= 7 && it.value().isArray(),
              "crossover appears only after the original Hospital opening");
        for (const auto &value : it.value().toArray()) {
            const auto id = value.toString();
            const auto *species = catalog.find(id);
            check(value.isString() && species && species->combatEligible && species->progressionCatalog &&
                      species->stats.level >= 1 && species->stats.hp > 0 && species->stats.mp >= 0 &&
                      !species->skills.isEmpty() && !claimed.contains(id),
                  "each encounter profile has a unique valid shared combat profile");
            check(catalog.encounterStage(id) == stage, "runtime stage matches crossover campaign placement");
            claimed.insert(id);
            ++encounterProfiles;
        }
    }
    for (auto it = roles.begin(); it != roles.end(); ++it) {
        check(it.key() == "boss" && it.value().isArray(), "only explicitly gated boss role is excluded from random pools");
        for (const auto &value : it.value().toArray()) {
            const auto id = value.toString();
            check(value.isString() && catalog.find(id) && !claimed.contains(id) &&
                      catalog.encounterStage(id) == -1,
                  "boss crossover remains outside common encounter pools");
            claimed.insert(id);
        }
    }
    for (const auto &value : unresolved) {
        const auto id = value.toString();
        check(value.isString() && catalog.find(id) && !claimed.contains(id) &&
                  catalog.encounterStage(id) == -1,
              "uncertain Nocturne provenance does not get silently classified or inserted");
        claimed.insert(id);
    }

    int unmarked = 0;
    QFile index(root + "/catalog/demons.json");
    check(index.open(QIODevice::ReadOnly), "catalog index opens for provenance audit");
    const auto ids = QJsonDocument::fromJson(index.readAll()).object().value("demons").toArray();
    for (const auto &entry : ids) {
        const auto id = entry.toObject().value("id").toString();
        const auto *species = catalog.find(id);
        if (!species || !species->combatEligible) continue;
        QFile definition(root + "/catalog/characters/" + id + ".json");
        check(definition.open(QIODevice::ReadOnly), "active species definition opens");
        if (!QJsonDocument::fromJson(definition.readAll()).object().contains("nocturneSource")) {
            ++unmarked;
            check(claimed.contains(id), "every unmarked active profile has an explicit campaign/boss/provenance disposition");
        }
    }
    check(unmarked == claimed.size() && encounterProfiles == 49 && unresolved.size() == 1,
          "all 55 source-unmarked profiles are accounted for without treating Alice as confirmed crossover");

    const auto opening = simulation::encounterSpecies(catalog, catalog.ids(), 99, 0);
    check(!opening.isEmpty() && std::all_of(opening.begin(), opening.end(), [&](const QString &id) {
              return catalog.encounterStage(id) == 0;
          }), "crossover additions do not alter the original Hospital opening pool");
    for (int stage = 1; stage <= 7; ++stage) {
        const auto pool = simulation::encounterSpecies(catalog, catalog.ids(), 99, stage);
        check(!pool.isEmpty() && std::all_of(pool.begin(), pool.end(), [&](const QString &id) {
                  return catalog.encounterStage(id) == stage;
              }), "all generated opponents stay within the explicit campaign chapter");
    }
    return 0;
}
