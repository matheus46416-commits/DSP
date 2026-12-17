#include "Core.h"
#include <QCoreApplication>
#include <QElapsedTimer>
#include <cstdio>
#include <cstdlib>
using namespace dsp;
static void check(bool ok, const char *msg) {
    if (!ok) { std::fprintf(stderr, "FAIL: %s\n", msg); std::exit(1); }
}
int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    DemonCatalog catalog;
    check(catalog.load(QStringLiteral(JACKFROST_SOURCE_DIR) + "/catalog/logic-test-fixture.json"), "catalog");
    DemonManager manager(catalog), restored(catalog);
    manager.limit = restored.limit = 128; // Deliberately attempt to bypass the hard cap.
    QElapsedTimer timer; timer.start();
    for (int cycle = 0; cycle < 320; ++cycle) {
        for (int i = 0; i < DemonManager::MaxActive; ++i)
            check(!manager.summon("JackFrost", QPoint(i, cycle)).isEmpty(), "summon");
        check(manager.summon("JackFrost", {}).isEmpty(), "limit");
        for (int step = 0; step < 60; ++step) manager.advance(1.0 / 60);
        const auto snapshot = manager.json();
        check(restored.restore(snapshot), "restore");
        check(restored.json() == snapshot, "round trip");
        auto invalid = snapshot; auto extra = snapshot.at(0).toObject(); int candidate = 0; do { extra["id"] = QString::number(candidate++, 36); } while (manager.instances.contains(extra["id"].toString())); invalid.append(extra);
        check(!restored.restore(invalid) && restored.json() == snapshot, "atomic failure");
        for (const auto &id : manager.instances.keys()) check(manager.play(id, "exorcise"), "remove");
        check(manager.json().isEmpty(), "removing excluded");
        for (int step = 0; step < 120; ++step) manager.advance(.1);
        check(manager.instances.isEmpty(), "cleanup");
    }
    std::printf("2560 lifecycle operations; elapsed %lld ms\n", static_cast<long long>(timer.elapsed()));
}
