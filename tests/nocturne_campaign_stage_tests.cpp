#include "SimulationPolicies.h"
#include <QCoreApplication>
#include <cstdio>
#include <cstdlib>

using namespace dsp;
static void check(bool ok, const char *message) {
    if (!ok) { std::fprintf(stderr, "FAIL: %s\n", message); std::exit(1); }
}

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    DemonCatalog catalog;
    check(catalog.load(QStringLiteral(DSP_STAGE_SOURCE_DIR) + "/catalog/demons.json"),
          "active catalog and encounter-stage data load");
    const auto all = catalog.ids();
    const auto stage0 = simulation::encounterSpecies(catalog, all, 1, 0);
    check(!stage0.isEmpty() &&
          std::all_of(stage0.begin(), stage0.end(), [&](const QString &id) {
              return catalog.encounterStage(id) == 0;
          }) &&
          !stage0.contains("JackFrost") && !stage0.contains("Dionysus") &&
          !stage0.contains("ProtagonistMosca"),
          "opening pool follows Hospital table and excludes later/crossover/auxiliary entries");
    for (const auto &id : {"Kodama", "Preta", "Shikigami", "HuaPo"})
        check(catalog.encounterStage(id) == 0, "all documented pre-Forneus Hospital species belong to stage 0");
    const auto stage1 = simulation::encounterSpecies(catalog, all, 1, 1);
    check(!stage1.isEmpty() && stage1.contains("Pixie") && !stage1.contains("Kodama") &&
          !stage1.contains("Thor"), "level remains secondary to the unlocked regional stage");
    const auto highLevelOpening = simulation::encounterSpecies(catalog, all, 99, 0);
    check(!highLevelOpening.isEmpty() && !highLevelOpening.contains("Surt") &&
          std::all_of(highLevelOpening.begin(), highLevelOpening.end(), [&](const QString &id) {
              return catalog.encounterStage(id) == 0;
          }),
          "high protagonist level cannot leak later-region species into the opening chapter");
    check(!simulation::encounterSpecies(catalog, all, 99, 7).contains("Kagutsuchi"),
          "final story boss is not promoted into a common random encounter");
    check(simulation::encounterSpecies(catalog, all, 1, 8).isEmpty() &&
          simulation::encounterSpecies(catalog, {"Dionysus"}, 1, 1).isEmpty(),
          "unknown stage and crossover-only availability do not fall back globally");
    const auto deterministic = simulation::encounterParty(catalog, all, 1, 3,
        [](quint32) { return quint32(0); }, 0);
    check(!deterministic.isEmpty() &&
          std::all_of(deterministic.begin(), deterministic.end(), [&](const QString &id) {
              return catalog.encounterStage(id) == 0;
          }), "seeded candidate selection keeps every opponent in the active chapter");
    check(simulation::campaignStageAfterBoss(0, "Forneus") == 1 &&
          simulation::campaignStageAfterBoss(1, "Matador") == 2 &&
          simulation::campaignStageAfterBoss(3, "Forneus") == 3 &&
          simulation::campaignStageAfterBoss(4, "Dante") == 4 &&
          simulation::campaignStageAfterBoss(5, "Surt") == 6 &&
          simulation::campaignStageAfterBoss(6, "Mada") == 7,
          "original milestones advance monotonically while crossover/old wins do not regress");
    check(simulation::campaignStageAfterBoss(-4, "unknown") == 0 &&
          simulation::campaignStageAfterBoss(99, "unknown") == 7,
          "stage migration clamps invalid values");
    return 0;
}
