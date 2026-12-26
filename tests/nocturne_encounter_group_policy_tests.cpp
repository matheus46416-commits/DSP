#include "SimulationPolicies.h"
#include <QCoreApplication>
#include <QRandomGenerator>
#include <cstdlib>
#include <iostream>

static void check(bool condition, const char *message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        std::exit(1);
    }
}

static dsp::simulation::BoundedRoll seededRoll(quint32 seed) {
    auto state = std::make_shared<quint32>(seed);
    return [state](quint32 upper) {
        *state = *state * 1664525u + 1013904223u;
        return upper == 0 ? 0u : *state % upper;
    };
}

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    using dsp::simulation::encounterGroupSize;
    for (const int level : {1, 25, 26, 51, 76, 99}) {
        for (quint32 roll = 0; roll < 4; ++roll) {
            check(encounterGroupSize(level, 4, roll) == int(roll) + 1,
                  "all four encounter sizes are available at every Demi-Fiend level");
        }
    }
    for (int capacity = 1; capacity <= 4; ++capacity) {
        for (quint32 roll = 0; roll < 4; ++roll) {
            check(encounterGroupSize(1, capacity, roll) ==
                      std::min(int(roll) + 1, capacity),
                  "opponent count is bounded by free encounter capacity");
        }
    }
    check(encounterGroupSize(99, 0, 99) == 0,
          "no available opponent capacity suppresses an encounter");
    check(encounterGroupSize(-50, 3, 0) == 1 && encounterGroupSize(1000, 4, 3) == 4,
          "out-of-range levels do not change the supported encounter-size range");

    QRandomGenerator rng(0x5eedu);
    int counts[4]{};
    constexpr int samples = 120000;
    for (int i = 0; i < samples; ++i)
        ++counts[encounterGroupSize(99, 4, rng.bounded(4)) - 1];
    for (const auto count : counts)
        check(std::abs(count - samples / 4) <= 700,
              "seeded four-way group-size distribution stays within 1% tolerance");

    dsp::DemonCatalog catalog;
    QString error;
    check(catalog.load(QStringLiteral(DSP_SOURCE_DIR) + "/catalog/logic-test-fixture.json", &error),
          "encounter fixture loads");
    const auto available = catalog.ids();
    const auto first = dsp::simulation::encounterParty(catalog, available, 20, 3, seededRoll(1234));
    const auto repeat = dsp::simulation::encounterParty(catalog, available, 20, 3, seededRoll(1234));
    check(first == repeat && first.size() == 3, "fixed seed reproduces multi-opponent selection");
    int totalLevel = 0;
    for (const auto &id : first) {
        const auto *species = catalog.find(id);
        check(species && species->stats.level >= 12 && species->stats.level <= 23,
              "selected opponents stay in the protagonist-relative band");
        totalLevel += species->stats.level;
    }
    check(totalLevel <= 60, "collective opponent level respects the Demi-Fiend budget");
    const auto sparse = dsp::simulation::encounterParty(catalog, {"Thor"}, 1, 4, seededRoll(1));
    check(sparse == QStringList{"Thor", "Thor", "Thor", "Thor"},
          "nearest valid fallback can repeat an enemy species to fill the requested group");
    check(dsp::simulation::encounterParty(catalog, {"missing"}, 20, 3, seededRoll(1)).isEmpty(),
          "unknown-only candidates remain empty");
    check(dsp::simulation::encounterParty(catalog, available, 20, 0, seededRoll(1)).isEmpty(),
          "zero requested opponents remains empty");
    return 0;
}
