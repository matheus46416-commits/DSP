#include "Service.h"
#include <QApplication>
#include <QTemporaryDir>
#include <QFile>
#include <QJsonDocument>
#include <QDialog>
#include <QListWidget>
#include <cstdio>
#include <cstdlib>
namespace dsp {
struct ModuleBoundaryTestAccess {
    static void check(bool condition, const char *message) {
        if (!condition) { std::fprintf(stderr, "FAIL: %s\n", message); std::exit(1); }
    }
    static void run() {
        QTemporaryDir dir;
        check(dir.isValid(), "temporary directory");
        qputenv("DSP_DATA_DIR", dir.path().toUtf8());
        Service s;
        check(s.catalog.load(QStringLiteral(JACKFROST_SOURCE_DIR) + "/catalog/logic-test-fixture.json"), "catalog");
        const auto first = s.manager.summon("JackFrost", {10,20});
        const auto boss = s.manager.summon("JackFrost", {30,40});
        check(!first.isEmpty() && !boss.isEmpty(), "summon");
        s.encounterBossId = boss;
        s.dirty = true;
        check(s.save(), "save");
        check(!s.dirty, "successful save clears dirty");
        QFile file(dir.filePath("config.json"));
        check(file.open(QIODevice::ReadOnly), "open saved config");
        const auto entries = QJsonDocument::fromJson(file.readAll()).object()["instances"].toArray();
        check(entries.size() == 1, "encounter excluded");
        check(entries.at(0).toObject()["id"].toString() == first, "identity preserved");
        check(!entries.at(0).toObject().contains("level"), "legacy snapshot schema");
        check(!s.wanderBlocked(), "normal movement");
        s.mode = "command";
        check(s.wanderBlocked(), "command blocks movement");
        s.mode = "move";
        check(s.wanderBlocked(), "move blocks movement");
        s.mode = "normal";
        s.reportUntil[first] = 100;
        check(s.interactionPresentationActive() && s.wanderBlocked(), "report blocks movement");
        s.syncBattleEffects(99);
        check(s.reportUntil.contains(first), "report retained before deadline");
        s.syncBattleEffects(100);
        check(!s.reportUntil.contains(first) && !s.wanderBlocked(), "report expires at deadline");
        check(UnlockNoticeDurationMs == 5000 && !unlockNoticeVisible(-1) &&
              unlockNoticeVisible(0) && unlockNoticeVisible(4999) && !unlockNoticeVisible(5000) &&
              !unlockNoticeVisible(10000), "unlock notice deadline");
        s.showPanel();
        const auto *catalogEntries=s.panel->findChild<QListWidget*>("catalogEntries");
        check(catalogEntries && catalogEntries->count()>0,"catalog panel contains entries");
        for(int n=0;n<catalogEntries->count();++n)
            check(catalogEntries->item(n)->toolTip().isEmpty(),"no catalog description tooltip");
        s.panel->hide();
        check(OverlayWidget::spawnBounds(1.F) == QRect(55,39,170,285), "original footprint");
        check(OverlayWidget::spawnBounds(2.F) == QRect(115,114,330,504), "scaled footprint");
    }
};
}
int main(int argc, char **argv) {
    QApplication app(argc, argv);
    dsp::ModuleBoundaryTestAccess::run();
}
