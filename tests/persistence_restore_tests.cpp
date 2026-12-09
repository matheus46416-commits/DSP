#include "Service.h"
#include <QApplication>
#include <QTemporaryDir>
#include <cstdio>
#include <cstdlib>
namespace dsp {
struct ModuleBoundaryTestAccess {
    static void check(bool ok, const char *msg) {
        if (!ok) { std::fprintf(stderr, "FAIL: %s\n", msg); std::exit(1); }
    }
    static void run() {
        QTemporaryDir dir;
        check(dir.isValid(), "temporary directory");
        qputenv("DSP_DATA_DIR", dir.path().toUtf8());
        Service s;
        check(s.catalog.load(QStringLiteral(JACKFROST_SOURCE_DIR) + "/catalog/logic-test-fixture.json"), "catalog");
        check(s.manager.restore(QJsonArray{QJsonObject{{"id","abcde"},{"species","JackFrost"},{"x",12},{"y",34}}}), "initial fixture");
        const QString id = "abcde";
        check(!id.isEmpty(), "summon");
        check(s.save(), "save");
        check(s.config.load(), "reload config");
        auto entries = s.config.values["instances"].toArray();
        check(entries.size() == 1, "saved entry");
        const bool hasLegacyZombie = s.catalog.find("ZombieSMT") != nullptr;
        entries.append(QJsonObject{{"id","zzzzz"},{"species","Zombie"}});
        entries.append(QJsonObject{{"id","wwwww"},{"species","Zombieman"}});
        entries.append(QJsonObject{{"id","shado"},{"species","Shadow"}});
        entries.append(QJsonObject{{"id","shasm"},{"species","ShadowSMT"}});
        entries.append(QJsonObject{{"id","yyyyy"},{"species","Thor"}});
        entries.append(QJsonObject{{"id","xxxxx"},{"species","UnknownSpecies"}});
        s.config.values["instances"] = entries;
        s.config.values["bossUnlocks"] = QJsonArray{};
        s.config.values["restore"] = false;
        check(s.restoreSnapshots(nullptr) && s.manager.instances.size() == 1, "disabled restore");
        s.manager.instances.clear();
        s.config.values["restore"] = true;
        check(s.restoreSnapshots(nullptr), "restore");
        const int expected = 2 + int(hasLegacyZombie);
        check(s.manager.instances.size() == expected, "filter locked, retired and unknown species");
        check(!s.manager.instances.contains("shado") && !s.manager.instances.contains("shasm"),
              "retired Shadow snapshots ignored");
        check(s.manager.instances.value("wwwww").species == "Zombieman", "preserved Doom character");
        check(s.manager.instances.contains(id) && s.manager.instances.value(id).position == QPoint(12,34), "round trip identity and position");
        if (hasLegacyZombie)
            check(s.manager.instances.value("zzzzz").species == "ZombieSMT", "legacy alias");
        else
            check(!s.manager.instances.contains("zzzzz"), "retired SMT zombie snapshot ignored");
        s.config.values["bossUnlocks"] = QJsonArray{QStringLiteral("Thor")};
        check(s.restoreSnapshots(nullptr) && s.manager.instances.contains("yyyyy"), "unlocked boss");
        entries.append(entries.at(0));
        s.config.values["instances"] = entries;
        QString error;
        check(!s.restoreSnapshots(&error) && !error.isEmpty(), "reject duplicate id");
        check(s.manager.instances.size() == expected + 1 && s.manager.instances.contains(id), "failed restore preserves state");
    }
};
}
int main(int argc, char **argv) {
    QApplication app(argc, argv);
    dsp::ModuleBoundaryTestAccess::run();
}
