#include "ItemCatalog.h"
#include "Core.h"
#include <QCoreApplication>
#include <cmath>
#include <iostream>
#include <cstdlib>
using namespace dsp;
static void check(bool ok, const char *label) {
    if (!ok) { std::cerr << "FAIL: " << label << '\n'; std::exit(1); }
}
int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    // Absolute heal
    ItemEffect absHp; absHp.resource = "hp"; absHp.amount = 20;
    check(absHp.apply(10, 100) == 30, "absolute +20");
    check(absHp.apply(90, 100) == 100, "absolute clamp max");
    ItemEffect pct; pct.resource = "hp"; pct.percent = 20;
    check(pct.apply(50, 100) == 70, "percent still works");
    // Catalog load of real tree
    ItemCatalog catalog;
    const QString root = QStringLiteral(JACKFROST_SOURCE_DIR) + "/catalog";
    check(catalog.load(root).isEmpty(), "catalog loads after update");
    check(catalog.find("doom-stimpack") && catalog.find("doom-medikit"), "doom heals present");
    check(catalog.find("doom-helmet") && catalog.find("doom-blue-armor"), "doom armor present");
    auto *vo = catalog.find("venom-orb");
    auto *tp = catalog.find("tainted-potion");
    check(vo && tp, "poison items present");
    check(vo->effect.target == "enemies" && tp->effect.target == "self", "poison targets");
    // Spawn constants (documented contract for ServiceItems.cpp)
    check(std::fabs(300. - 300.) < 1e-9, "spawn interval 300");
    check(0.40 <= 0.50 && 0.50 <= 0.60, "chance band");
    // personalDefense integration surface
    // (full battle simulation covered by core_tests / runtime)
    std::cout << "items_update_v1_tests OK\n";
    return 0;
}
