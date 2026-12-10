#include "Service.h"
#include "HudFrameChecks.h"
#include "BossAudio.h"
#include <QEventLoop>
#include <QElapsedTimer>
#include <QThread>
#include "DesktopArena.h"
#include <QTemporaryDir>
#include <QFileInfo>
#include <QFile>
#include <QDir>
#include <QJsonDocument>
#include <QTimer>
#include <QApplication>
#include <QDesktopServices>
#include <QMouseEvent>
#include <QScreen>
#include <QSurfaceFormat>
#include <QUrlQuery>
#include <cstdlib>
#include <stdexcept>
#include <iostream>

class UrlRecorder final : public QObject {
    Q_OBJECT
  public:
    QList<QUrl> urls;
  public slots:
    void record(const QUrl &url) {
        urls << url;
    }
};
static int checks = 0;
static void check(bool value, const char *message) {
    ++checks;
    if (!value) {
        std::cerr << "FAIL: " << message << '\n';
        throw std::runtime_error(message);
    }
}
// Test-only access to the actual Service encounter entry point. Production
// startup, the Herobrine trigger, stats, skills, AI and rewards stay untouched.
namespace dsp {
struct HerobrineScenarioTestAccess {
    static int run(QApplication &app, int scenario, bool verifyOnly) {
        QTemporaryDir data;
        check(data.isValid(), "isolated Herobrine test data");
        qputenv("DSP_DATA_DIR",data.path().toUtf8());
        qputenv("DSP_BENCHMARK_CONTROLLED","1");
        qputenv("DSP_BENCHMARK_ALLOW_OVERLAP","1");
        Service service;
        QString error;
        if (!service.start(&error)) {
            std::cerr << qPrintable(error) << '\n';
            return 1;
        }
        check(service.manager.instances.isEmpty(),"no unrelated startup characters");
        const QStringList roster = scenario==4
            ? QStringList{"DemiFiend","Sonic","Creeper","Enderman"} : QStringList{"Steve"};
        const int level = scenario==1 ? 10 : scenario==2 ? 30 : 70;
        // A clean checkout may have the legacy level-99 DemiFiend definition.
        // Do not fake its progression or silently change the requested level.
        // The imported, current local Nocturne catalog supports level 70.
        for (const auto &species : roster + QStringList{"Herobrine"}) {
            const auto *definition=service.catalog.find(species);
            if (!definition || definition->id!=species ||
                (species!="Herobrine" && (level<definition->stats.level ||
                    level>definition->stats.level+definition->gainLimit()))) {
                std::cerr << "Scenario requires the current character JSON for "
                          << qPrintable(species) << " at the requested level.\n";
                return verifyOnly ? 77 : 1;
            }
        }
        // Only the disposable session gets the prerequisites for the genuine
        // boss encounter. No changes to the user's save or catalog files.
        service.config.values["herobrineSightings"]=5;
        service.config.values["bossUnlocks"]=QJsonArray{};
        service.config.values["bossStreaks"]=QJsonObject{};
        // Explicit opt-in to window minimization for the interactive run only.
        service.config.values["allowDesktopActions"]=!verifyOnly;
        check(HerobrineBattleAudio::resourceAvailable(),"embedded Herobrine theme available");
        QStringList party;
        for (const auto &species : roster) {
            const auto *definition=service.catalog.find(species);
            const auto id=service.summonAtDefaultPosition(species,&error);
            if (id.isEmpty()) {
                std::cerr << qPrintable(error) << '\n';
                return 1;
            }
            auto &unit=service.manager.instances[id];
            unit.levelsGained=level-definition->stats.level;
            unit.stats=unit.effectiveStats(*definition);
            unit.tactic="manual";
            check(unit.stats.level==level,"exact requested player level");
            check(unit.stats.hp==unit.maxHp(*definition) &&
                  unit.stats.mp==unit.maxMp(*definition),"full starting HP/SP");
            party << id;
            std::cout << qPrintable(species) << " level " << unit.stats.level
                      << " HP " << unit.stats.hp << " SP " << unit.stats.mp
                      << " manual\n";
        }
        if (verifyOnly) {
            check(service.beginHerobrineIntro(party,true,false,&error),"silent production intro starts");
            check(!service.startBattle(party,{},&error,true),"concurrent battle rejected during intro");
            check(service.execute({"battle","stop"}).ok,"intro can be cancelled");
            check(service.herobrineIntroParty.isEmpty() && !service.battle.active() &&
                  !service.herobrineAudio,"cancelled intro cannot start a battle");
        }
        if (!service.beginHerobrineIntro(party,verifyOnly,!verifyOnly,&error)) {
            std::cerr << "Herobrine encounter: " << qPrintable(error) << '\n';
            return 1;
        }
        const QElapsedTimer introClock=service.herobrineIntroClock;
        QEventLoop intro;
        QTimer poll;
        poll.setInterval(10);
        bool earlyReveal=false;
        QObject::connect(&poll,&QTimer::timeout,&intro,[&] {
            if (introClock.elapsed()<5000 &&
                (service.battle.active() || !service.windows.isEmpty() || service.desktopArena))
                earlyReveal=true;
            if (service.herobrineIntroParty.isEmpty()) intro.quit();
        });
        QObject::connect(&app,&QCoreApplication::aboutToQuit,&intro,&QEventLoop::quit);
        poll.start();
        QTimer::singleShot(30000,&intro,&QEventLoop::quit);
        intro.exec();
        poll.stop();
        check(introClock.elapsed()>=5000 && !earlyReveal,"five seconds before reveal");
        check(service.herobrineIntroParty.isEmpty(),"production intro completed");
        check(service.battle.active(),"real battle active at startup");
        check(service.encounterBossSpecies=="Herobrine","real Herobrine encounter");
        if (service.desktopArena) {
            const auto *arena=service.arenaCatalog.find(service.desktopArena->property("dspArenaId").toString());
            check(arena && arena->boss=="Herobrine","Herobrine uses its external boss arena");
        }
        check(service.encounterFirst==party && service.encounterSecond.size()==1 &&
              service.encounterSecond.first()==service.encounterBossId,"exact encounter teams");
        check(service.manager.instances.size()==party.size()+1,"no extra combatants");
        const auto &boss=service.manager.instances[service.encounterBossId];
        check(boss.species=="Herobrine" && boss.tactic=="attack","unchanged automatic boss tactic");
        const auto *bossDefinition=service.catalog.find("Herobrine");
        int bossLevel=bossDefinition->stats.level;
        for(int unlock:bossDefinition->unlockLevels) bossLevel=std::max(bossLevel,unlock);
        check(boss.stats.level==bossLevel,"original boss progression");
        for (const auto &id : party) {
            const auto &unit=service.manager.instances[id];
            check(unit.tactic=="manual" && unit.stats.level==level &&
                  service.battle.displayTeam(id)==1,"manual player team");
        }
        check(service.battle.displayTeam(service.encounterBossId)==2,"boss alone on opposing team");
        if (service.battle.activeTeam()==0) {
            check(service.battle.awaitingManual(),"manual input awaited on player turn");
            check(!service.battle.manualMoves().isEmpty(),"manual moves available");
            const int turn=service.battle.turn();
            const auto actor=service.battle.currentActor();
            service.battle.step();
            check(service.battle.turn()==turn && service.battle.currentActor()==actor &&
                  service.battle.awaitingManual(),"automatic step cannot take manual turn");
        }
        service.dirty=true;
        service.syncWindows();
        std::cout << "Herobrine scenario " << scenario << " ready; boss level "
                  << boss.stats.level << "\n" << std::flush;
        if (verifyOnly) {
            // Automated runs must never alter the actual system volume.
            QTimer::singleShot(0,&app,[&] {
                if (!service.execute({"quit"}).ok) app.exit(92);
            });
            QTimer::singleShot(3000,&app,[&] {app.exit(91);});
        } else {
            std::cout << "Use the active character's manual move menu. "
                         "Exit DSP from its menu to end this isolated test.\n"
                      << std::flush;
        }
        const int exitCode=app.exec();
        if (verifyOnly) {
            std::cout << "Herobrine scenario " << scenario
                      << " shutdown exit code " << exitCode << "\n" << std::flush;
            check(exitCode==0,"scenario quits normally with the boss arena present");
            check(!service.desktopArena,"boss arena released by explicit shutdown");
            check(!service.herobrineAudio,"battle audio released by explicit shutdown");
            std::cout << "Herobrine scenario " << scenario << " regression passed\n";
        }
        return exitCode;
    }
};
} // namespace dsp

static void mouse(OverlayWidget &widget, QEvent::Type type, QPoint global, Qt::MouseButton button,
                  Qt::MouseButtons buttons) {
    QMouseEvent event(type, widget.mapFromGlobal(global), global, button, buttons, Qt::NoModifier);
    QApplication::sendEvent(&widget, &event);
}
int main(int argc, char **argv) {
    // A silent mock child lets CTest exercise early failure, EOF and stop
    // without a real sound device or touching the user's mixer.
    if (argc==3 && QByteArray(argv[1])=="--mock-herobrine-audio") {
        if (QByteArray(argv[2])=="fail") return 3;
        if (QByteArray(argv[2])=="eof") {
            QThread::msleep(1300);
            return 0;
        }
        return 2;
    }
    QSurfaceFormat format;
    format.setVersion(3, 3);
    format.setProfile(QSurfaceFormat::CoreProfile);
    format.setAlphaBufferSize(8);
    format.setDepthBufferSize(24);
    QSurfaceFormat::setDefaultFormat(format);
    QApplication app(argc, argv);
    app.setApplicationName("DSP-desktop-tests");
    app.setQuitOnLastWindowClosed(false);
    try {
    const auto arguments=app.arguments();
    if (arguments.value(1)=="--herobrine-audio-lifecycle") {
        dsp::HerobrineLoopPlayer player;
        const auto exe=QCoreApplication::applicationFilePath();
        check(player.start({{exe,{"--mock-herobrine-audio","fail"}},
                            {exe,{"--mock-herobrine-audio","eof"}}}),
              "early failure falls back to a working player");
        check(player.successfulStarts()==1 && player.running(),"player survives startup");
        QEventLoop loop;
        QTimer::singleShot(2300,&loop,&QEventLoop::quit);
        loop.exec();
        check(player.successfulStarts()>=2 && !player.failed(),"EOF automatically restarts track");
        player.stop();
        const int count=player.successfulStarts();
        QEventLoop stopped;
        QTimer::singleShot(350,&stopped,&QEventLoop::quit);
        stopped.exec();
        check(!player.running() && player.successfulStarts()==count,"stop prevents restarts");
        std::cout << "Herobrine audio lifecycle passed\n";
        return 0;
    }
    if (arguments.value(1)=="--herobrine-scenario") {
        bool valid=false;
        const int scenario=arguments.value(2).toInt(&valid);
        const bool verify=arguments.value(3)=="--verify-start";
        if (!valid || scenario<1 || scenario>4 ||
            (arguments.size()!=3 && !(arguments.size()==4 && verify))) {
            std::cerr << "Usage: dsp-desktop-tests --herobrine-scenario 1|2|3|4 [--verify-start]\n";
            return 2;
        }
        return dsp::HerobrineScenarioTestAccess::run(app,scenario,verify);
    }
    if (app.arguments().contains("--empty-catalog")) {
        QTemporaryDir data, empty;
        check(data.isValid() && empty.isValid(), "isolated empty catalog");
        qputenv("DSP_DATA_DIR", data.path().toUtf8());
        // Even a nonempty historical manifest must not resurrect a deleted
        // species. Only the individual characters directory is authoritative.
        check(QDir(empty.path()).mkdir("characters"),"empty characters directory");
        QFile stale(empty.filePath("demons.json"));
        check(stale.open(QIODevice::WriteOnly),"write stale manifest");
        check(stale.write(R"({"maxLevel":99,"demons":[{"id":"JackFrost"},{"id":"Crash"}]})")>0,
              "stale manifest populated");
        stale.close();
        qputenv("DSP_CATALOG_PATH", empty.filePath("demons.json").toUtf8());
        qunsetenv("DSP_BENCHMARK_CONTROLLED");
        dsp::Service service;
        QString error;
        check(service.start(&error), "ordinary startup with zero definitions");
        const auto active = service.execute({"list-active"});
        check(active.ok && QJsonDocument::fromJson(active.text.toUtf8()).array().isEmpty(),
              "no phantom startup character");
        check(!service.execute({"summon-random"}).ok, "empty random pool rejected");
        check(!service.execute({"summon","JackFrost"}).ok, "missing species rejected");
        check(!service.execute({"crash","show"}).ok, "missing special species rejected");
        QTimer::singleShot(0, &app, [&] {
            if (!service.execute({"quit"}).ok) app.exit(92);
        });
        QTimer::singleShot(3000, &app, [&] { app.exit(91); });
        check(app.exec()==0, "empty catalog daemon quits normally");
        return 0;
    }
    if (app.arguments().contains("--controlled-start")) {
        QTemporaryDir data;
        check(data.isValid(), "isolated controlled benchmark directory");
        qputenv("DSP_DATA_DIR", data.path().toUtf8());
        qputenv("DSP_BENCHMARK_CONTROLLED", "1");
        {
            dsp::Service service;
            QString error;
            check(service.start(&error), "controlled service starts");
            const auto active = service.execute({"list-active"});
            const auto snapshot = QJsonDocument::fromJson(active.text.toUtf8());
            check(active.ok && snapshot.isArray() && snapshot.array().isEmpty(),
                  "controlled benchmark starts with zero characters");
            QTimer::singleShot(0, &app, [&] {
                if (!service.execute({"quit"}).ok) app.exit(92);
            });
            QTimer::singleShot(3000, &app, [&] { app.exit(91); });
            check(app.exec() == 0, "controlled daemon quits normally");
        }
        check(!QFileInfo::exists(data.filePath("daemon.lock")), "controlled startup lock removed");
        std::cout << "Controlled startup regression passed\n";
        return 0;
    }
#ifdef Q_OS_WIN
    if (app.arguments().contains("--quit-with-arena")) {
        QTemporaryDir data;
        check(data.isValid(), "isolated shutdown data directory");
        qputenv("DSP_DATA_DIR", data.path().toUtf8());
        dsp::Service service;
        // An ordinary close must still be rejected, but explicit quit must
        // leave the application event loop even with this window visible.
        // Use a synthetic external image, independent of editable user arenas.
        const QString backdrop=data.filePath("arena.png");
        QImage fixture(32,32,QImage::Format_RGB32);
        fixture.fill(Qt::black);
        check(fixture.save(backdrop),"external arena fixture saved");
        dsp::ArenaDefinition definition;
        definition.id="shutdown-fixture";
        definition.name="Shutdown fixture";
        definition.image=backdrop;
        dsp::DesktopArena arena(definition);
        arena.resize(32, 32);
        arena.show();
        check(!arena.close() && arena.isVisible(), "arena rejects ordinary close");
        QTimer::singleShot(0, &app, [&] {
            if (!service.execute({"quit"}).ok) app.exit(92);
        });
        QTimer::singleShot(3000, &app, [&] { app.exit(91); });
        check(app.exec() == 0, "explicit DSP quit exits with a close-vetoing arena");
        std::cout << "WIN-06 shutdown regression passed\n";
        return 0;
    }
#endif
    UrlRecorder recorder;
    QDesktopServices::setUrlHandler("https", &recorder, "record");
    dsp::Service service;
    check(service.execute({"wander", "status"}).text.contains("Wander: on"), "wander defaults on");
    check(!service.execute({"wander", "missing", "off"}).ok, "wander rejects unknown instance");
    check(!service.execute({"wander", "bad"}).ok, "wander rejects invalid option");

    auto response = service.execute({"ask", "Como usar João & gelo?"});
    check(response.ok && recorder.urls.size() == 1, "ask opens browser URL");
    check(recorder.urls.first().scheme() == "https" &&
              recorder.urls.first().host() == "duckduckgo.com",
          "search uses browser search provider");
    check(QUrlQuery(recorder.urls.first()).queryItemValue("q") == "Como usar João & gelo?",
          "question encoded without alteration");
    check(service.execute({"search", "notas", "do", "dia"}).ok && recorder.urls.size() == 2,
          "search alias opens browser");
    check(QUrlQuery(recorder.urls.last()).queryItemValue("q") == "notas do dia",
          "search terms preserved");
    check(!service.execute({"ask"}).ok && recorder.urls.size() == 2,
          "empty question never opens browser");
    check(!service.execute({"config", "set", "aiEndpoint", "\"https://example.invalid\""}).ok,
          "retired model settings rejected");
    check(!service.execute({"config", "set", "aiModel", "\"removed\""}).ok,
          "retired model names rejected");
    QDesktopServices::unsetUrlHandler("https");
    OverlayWidget first, second;
    first.move(80, 80);
    second.move(600, 80);
    first.setModelPath("model.DAE", false, 0, 0, {}, .64F);
    first.setProperty("previewTimeMs", 2400);
    first.show();
    second.show();
    for (int i = 0; i < 20; ++i)
        app.processEvents();
    QStringList actions;
    first.onAction = [&](const QString &action) { actions << action; };
    int moved = 0;
    first.onMoved = [&](QPoint) { ++moved; };
    const auto secondPosition = second.pos();
    for (const QString &mode :
         QStringList{"normal", "hit", "exorcise", "celebrate", "command", "battle", "move"}) {
        first.setInteractionMode(mode);
        first.move(80, 80);
        const auto start = first.mapToGlobal(QPoint(145, 242));
        const auto end = start + QPoint(95, 65);
        const int count = actions.size();
        mouse(first, QEvent::MouseButtonPress, start, Qt::LeftButton, Qt::LeftButton);
        check(first.isDragging(), "drag begins in every mode");
        mouse(first, QEvent::MouseMove, end, Qt::NoButton, Qt::LeftButton);
        mouse(first, QEvent::MouseButtonRelease, end, Qt::LeftButton, Qt::NoButton);
        check(first.pos() == QPoint(175, 145), "drag moves in every mode");
        check(actions.size() == count, "drag suppresses click actions, including exorcism");
        check(!first.isDragging(), "mouse released after drag");
        check(second.pos() == secondPosition, "other instance unaffected");
    }
    check(moved == 7, "all drags notify position persistence");
    const auto outside = first.mapToGlobal(QPoint(2, 2));
    mouse(first, QEvent::MouseButtonPress, outside, Qt::LeftButton, Qt::LeftButton);
    mouse(first, QEvent::MouseMove, outside + QPoint(40, 20), Qt::NoButton, Qt::LeftButton);
    mouse(first, QEvent::MouseButtonRelease, outside, Qt::LeftButton, Qt::NoButton);
    check(!first.isDragging() && moved == 7 && actions.isEmpty(), "transparent corner cannot start a drag");
    first.setInteractionMode("hit");
    const auto click = first.mapToGlobal(QPoint(145, 242));
    mouse(first, QEvent::MouseButtonPress, click, Qt::LeftButton, Qt::LeftButton);
    check(actions.isEmpty(), "press alone never executes action before drag decision");
    mouse(first, QEvent::MouseButtonRelease, click, Qt::LeftButton, Qt::NoButton);
    check(actions == QStringList{"hurt"}, "stationary click retains mode action");
    first.setInteractionMode("exorcise");
    auto start = first.mapToGlobal(QPoint(145, 242));
    mouse(first, QEvent::MouseButtonPress, start, Qt::LeftButton, Qt::LeftButton);
    mouse(first, QEvent::MouseMove, QPoint(-1000, -1000), Qt::NoButton, Qt::LeftButton);
    mouse(first, QEvent::MouseButtonRelease, QPoint(-1000, -1000), Qt::LeftButton, Qt::NoButton);
    const QRect screen = QGuiApplication::primaryScreen()->geometry();
    check(first.pos() + QPoint(60, 75) == screen.topLeft(),
          "transparent padding can cross the upper-left edge");
    first.move(80, 80);
    start = first.mapToGlobal(QPoint(145, 242));
    mouse(first, QEvent::MouseButtonPress, start, Qt::LeftButton, Qt::LeftButton);
    mouse(first, QEvent::MouseMove, screen.bottomRight(), Qt::NoButton, Qt::LeftButton);
    mouse(first, QEvent::MouseButtonRelease, screen.bottomRight(), Qt::LeftButton, Qt::NoButton);
    check(first.pos() + QPoint(219, 293) == screen.bottomRight(),
          "drag reaches the lower-right corner with the mouse on screen");
    check(OverlayWidget::constrainPosition(first.pos()) == first.pos(),
          "bottom-right position survives reload");
    check(actions == QStringList{"hurt"}, "boundary drag does not exorcise");
    first.setAnimation("exorcise", .8);
    auto checkShape = [&](const char *message) {
        const auto pixels = first.grabFramebuffer();
        bool matches = !pixels.isNull();
        for (int y = 0; matches && y < first.height(); ++y)
            for (int x = 0; x < first.width(); ++x) {
                const bool opaque = pixels.pixelColor(x, y).alpha() > 2;
                if (opaque != first.mask().contains(QPoint(x, y))) {
                    matches = false;
                    break;
                }
            }
        check(matches, message);
    };
    checkShape("seal and transparent gaps follow composed alpha");
    first.setAnimation("victory", 1.2);
    checkShape("animated silhouette follows composed alpha");
    check(!first.mask().contains(QPoint(6, 100)), "transparent padding passes through");
    first.setAnimation("idle", 0);
    first.move(80, 80);
    first.setProperty("previewTimeMs", 2400);
    first.setVitals(74, 78, 42, 45);
    const auto beforeImpact = first.grabFramebuffer();
    first.showImpact(4, false);
    checkShape("HUD pixels are included in the visible shape");
    const auto damageHud = first.grabFramebuffer();
    auto colorFound = [](const QImage &image, const QRect &area, const QColor &color) {
        for (int y = area.top(); y <= area.bottom(); ++y)
            for (int x = area.left(); x <= area.right(); ++x)
                if (image.pixelColor(x, y) == color)
                    return true;
        return false;
    };
    check(colorFound(damageHud, QRect(90, 299, 100, 16), QColor("#51f777")) &&
              colorFound(damageHud, QRect(90, 315, 100, 16), QColor("#ca83ff")) &&
              colorFound(damageHud, QRect(90, 299, 100, 32), Qt::black),
          "HP and SP HUD uses green and purple pixels on black panels");
    check(dsp::test::impactAboveModel(beforeImpact, damageHud, QColor("#ff4747")),
          "damage floats above the demon in red");
    first.showImpact(0, true);
    check(dsp::test::impactAboveModel(beforeImpact, first.grabFramebuffer(), QColor("#bdbdbd")),
          "miss floats above the demon in gray");
    std::cout << checks
              << " desktop checks passed: all modes draggable, two independent windows, click "
                 "threshold, browser-only questions\n";
    return 0;
    } catch (const std::exception &error) {
        std::cerr << "Desktop regression failed: " << error.what() << '\n';
        return 1;
    }
}
#include "desktop_tests.moc"
