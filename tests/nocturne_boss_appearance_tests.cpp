#include "BossAppearancePolicy.h"
#include <QCoreApplication>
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
    using dsp::simulation::bossAppearanceVitals;
    const auto thorFirst = bossAppearanceVitals("Thor", 0);
    const auto thorLater = bossAppearanceVitals("Thor", 1);
    const auto danteFirst = bossAppearanceVitals("Dante", 0);
    const auto danteLater = bossAppearanceVitals("Dante", 1);
    check(thorFirst && thorFirst->hp == 2000 && thorFirst->mp == 3000,
          "first Thor boss appearance uses guide vitals");
    check(thorLater && thorLater->hp == 8000 && thorLater->mp == 3000,
          "later Thor boss appearance has its separate HP profile");
    check(danteFirst && danteFirst->hp == 2400 && danteFirst->mp == 3000,
          "first Dante boss appearance uses guide vitals");
    check(danteLater && danteLater->hp == 5000 && danteLater->mp == 3000,
          "later Dante boss appearance has its separate HP profile");
    const auto matador = bossAppearanceVitals("Matador", 0);
    check(matador && matador->hp == 1000 && matador->mp == 500,
          "Matador appearance uses encounter-guide vitals");
    check(!bossAppearanceVitals("Thor", 2) && !bossAppearanceVitals("Dante", -1) &&
              !bossAppearanceVitals("Matador", 1) && !bossAppearanceVitals("TestCrossover", 0),
          "unknown and invalid appearance indices preserve catalog defaults");
    return 0;
}
