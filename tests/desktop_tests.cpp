#include "Service.h"
#include "HudFrameChecks.h"
#include "SimulationPolicies.h"
#include "BossAudio.h"
#include <QEventLoop>
#include <QElapsedTimer>
#include <QThread>
#include "DesktopArena.h"
#include <QTemporaryDir>
#include <QFileInfo>
#include <QFile>
#include <QSaveFile>
#include <QDir>
#include <QJsonDocument>
#include <QTimer>
#include <QApplication>
#include <QDesktopServices>
#include <QMouseEvent>
#include <QScreen>
#include <QPixmap>
#include <QSurfaceFormat>
#include <QUrlQuery>
#include <QPainter>
#include <QFontMetrics>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <limits>
#include <stdexcept>
#include <iostream>
#include <source_location>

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
static void check(bool value, const char *message,
                  const std::source_location location = std::source_location::current()) {
    ++checks;
    if (!value) {
        const std::string diagnostic = std::string(location.file_name()) + ":" +
            std::to_string(location.line()) + " check #" + std::to_string(checks) + ": " +
            (message && *message ? message : "(no error message supplied)");
        std::cerr << "FAIL: " << diagnostic << '\n';
        throw std::runtime_error(diagnostic);
    }
}
static void check(bool value, const QString &message,
                  const std::source_location location = std::source_location::current()) {
    check(value, message.toUtf8().constData(), location);
}
// Test-only access to the actual Service encounter entry point. Production
// startup, the Herobrine trigger, stats, skills, AI and rewards stay untouched.
namespace dsp {
struct HerobrineScenarioTestAccess {
    static int presentationRegression(const QString &test);
    static int run(QApplication &app, int scenario, bool verifyOnly) {
        QTemporaryDir data;
        check(data.isValid(), "isolated Herobrine test data");
        qputenv("DSP_DATA_DIR",data.path().toUtf8());
        qputenv("DSP_BENCHMARK_CONTROLLED","1");
        // These level 10/30/70 scenarios deliberately summon fixture rosters
        // without a campaign checkpoint; only this harness bypasses the lock.
        qputenv("DSP_BENCHMARK_ALLOW_LOCKED_SUMMONS", "1");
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
            // Verify actual compositor layers for the real roster and arena,
            // not just the logical battle-start flag. Freeze simulation but
            // continue rendering while the 2D/3D producers finish summoning.
            service.setPaused(true);
            QStringList expected=party;expected<<service.encounterBossId;
            QElapsedTimer rendering;rendering.start();
            bool presented=false;
            while(rendering.elapsed()<30000) {
                QApplication::processEvents();
                service.refreshSharedPresentation();
                presented=bool(service.sharedSurface);
                for(const auto &id:expected) {
                    auto *w=service.windows.value(id);
                    presented=presented && w && w->summonFinished() &&
                        service.sharedSurface->presents(w);
                }
                if(presented)break;
                QThread::msleep(15);
            }
            check(presented,"real Herobrine roster displayed on shared surface");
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


namespace dsp {
int HerobrineScenarioTestAccess::presentationRegression(const QString &test) {
    // Disposable definitions and asymmetric sprites; no production assets,
    // source files, or user saves are changed by this test.
    QTemporaryDir dir;
    check(dir.isValid(), "presentation regression temporary directory");
    qputenv("DSP_DATA_DIR", dir.path().toUtf8());
    QByteArray legacySaveBytes;
    if (test == "campaign-checkpoint-recovery") {
        const QJsonObject oldInstance{{"id", "old-campaign-instance"}, {"species", "DemiFiend"},
                                      {"level", 44}, {"levelsGained", 43}, {"experience", 9000},
                                      {"hp", 999}, {"mp", 999}};
        const QJsonObject legacy{{"desktopScale", 0.9}, {"volume", 37},
            {"shortcuts", QJsonObject{{"normal", "Ctrl+1"}}},
            {"instances", QJsonArray{oldInstance}},
            {"bossWins", QJsonObject{{"Forneus", 8}}},
            {"bossUnlocks", QJsonArray{"Forneus", "Matador"}},
            {"commonEnemyUnlocks", QJsonArray{"JackFrost"}},
            {"checkpointBoss", "Matador"}, {"campaignStage", 2},
            {"checkpoint", QJsonObject{{"instances", QJsonArray{oldInstance}}, {"boss", "Matador"}}}};
        legacySaveBytes = QJsonDocument(legacy).toJson();
        QFile legacyFile(dir.filePath("config.json"));
        check(legacyFile.open(QIODevice::WriteOnly) && legacyFile.write(legacySaveBytes) == legacySaveBytes.size(),
              "legacy campaign fixture is written before Service startup");
    }
    const bool formation=test.startsWith("formation-");
    const bool boss=test.startsWith("boss-");
    const bool visibility=test=="herobrine-visibility";
    if (formation || boss || visibility) {
        qputenv("DSP_BENCHMARK_CONTROLLED","1");
        qunsetenv("DSP_BENCHMARK_ALLOW_OVERLAP");
    }
    Service s;
    if (test == "campaign-summon-contract") {
        qputenv("DSP_BENCHMARK_ALLOW_LOCKED_SUMMONS", "1");
        QString error;
        check(s.catalog.load(QStringLiteral(JACKFROST_SOURCE_DIR) + "/catalog/demons.json", &error), error);
        s.manager.limit = 8;
        s.config.values["desktopArena"] = false;
        check(s.initializeCampaign(&error), error);
        const auto hero = s.protagonistInstanceId();
        QStringList allies;
        for (const auto &species : {QStringLiteral("Steve"), QStringLiteral("Mario")}) {
            const auto id = s.summonAtDefaultPosition(species, &error);
            check(!id.isEmpty(), error);
            allies.append(id);
        }
        check(s.summonAtDefaultPosition("Luigi", &error).isEmpty(),
              "fresh campaign cannot exceed three summoned allies including starter Pixie");
        check(s.execute({"exorcise", allies.first()}).ok,
              "exorcising an ally releases one summon slot");
        const auto replacement = s.summonAtDefaultPosition("Kodama", &error);
        check(!replacement.isEmpty(), error);
        const auto opponent = s.manager.summon("Kodama", {}, &error);
        check(!opponent.isEmpty(), error);
        s.manager.instances[opponent].playerOwned = false;
        QString pixie;
        for (auto it = s.manager.instances.cbegin(); it != s.manager.instances.cend(); ++it)
            if (it->species == "Pixie") pixie = it.key();
        const QStringList requestedAllies{allies.at(1), replacement, pixie};
        check(s.startBattle({hero}, requestedAllies + QStringList{opponent}, &error), error);
        for (const auto &id : requestedAllies)
            check(s.battle.encounterTeam(id) == 1,
                  "an allied player instance remains on Demi-Fiend's side");
        check(s.battle.encounterTeam(opponent) == 2,
              "a separate instance of the same species can be an opponent");
        check(s.manager.instances.value(replacement).species == s.manager.instances.value(opponent).species &&
              replacement != opponent,
              "team ownership belongs to the instance, not the species ID");
        for (const auto &id : s.encounterSecond)
            check(!s.manager.instances.value(id).playerOwned,
                  "no player-owned instance enters the opposing team");
        std::cout << "Campaign summon/team contract passed\n";
        return 0;
    }
    if (test == "campaign-checkpoint-recovery") {
        QString error;
        check(s.catalog.load(QStringLiteral(JACKFROST_SOURCE_DIR) + "/catalog/demons.json", &error), error);
        s.manager.limit = 8;
        check(s.config.load(&error), error);
        check(s.restoreSnapshots(&error), error);
        check(QFileInfo::exists(dir.filePath("config.json")), "legacy source file remains present during migration");
        const auto backups = QDir(dir.path()).entryList({"config.json.pre-checkpoint-v2-*.bak"}, QDir::Files);
        check(backups.size() == 1, "legacy campaign has one backup before the new checkpoint is written");
        QFile backup(dir.filePath(backups.first()));
        check(backup.open(QIODevice::ReadOnly) && backup.readAll() == legacySaveBytes,
              "legacy backup preserves the old save byte-for-byte");
        check(s.initializeCampaign(&error), error);
        check(s.config.values["desktopScale"].toDouble() == 0.9 &&
              s.config.values["volume"].toInt() == 37 &&
              s.config.values["shortcuts"].toObject()["normal"].toString() == "Ctrl+1",
              "new campaign preserves independent display, audio, and control preferences");
        const auto hero = s.protagonistInstanceId();
        auto *heroDefinition = s.catalog.find("DemiFiend");
        check(!hero.isEmpty() && heroDefinition, "checkpoint recovery has a valid protagonist");
        check(s.manager.instances.size() == 2 && s.manager.instances.value(hero).stats.level == 1 &&
              s.manager.instances.value(hero).stats.hp == 30 && s.manager.instances.value(hero).stats.mp == 12,
              "legacy campaign data is not mixed into the new level-1 Demi-Fiend and starter Pixie state");
        while (s.manager.instances[hero].stats.level < 10) {
            auto &unit = s.manager.instances[hero];
            unit.gainExperience(*heroDefinition, unit.experienceForNextLevel(*heroDefinition));
        }
        QString pixie;
        for (auto it = s.manager.instances.cbegin(); it != s.manager.instances.cend(); ++it)
            if (it->species == "Pixie") pixie = it.key();
        check(!pixie.isEmpty(), "starter Pixie is present in the checkpoint fixture");
        const auto *pixieDefinition = s.catalog.find("Pixie");
        auto &pixieUnit = s.manager.instances[pixie];
        pixieUnit.gainExperience(*pixieDefinition, pixieUnit.experienceForNextLevel(*pixieDefinition));
        pixieUnit.stats.hp = std::max(1, pixieUnit.stats.hp - 7);
        pixieUnit.stats.mp = std::max(0, pixieUnit.stats.mp - 3);
        s.config.values["commonEnemyUnlocks"] = QJsonArray{"JackFrost"};
        const auto jack = s.summonAtDefaultPosition("JackFrost", &error);
        check(!jack.isEmpty(), error);
        auto *jackDefinition = s.catalog.find("JackFrost");
        auto &jackUnit = s.manager.instances[jack];
        jackUnit.gainExperience(*jackDefinition, jackUnit.experienceForNextLevel(*jackDefinition) * 2);
        s.assignedTeams[hero] = 1;
        s.assignedTeams[pixie] = 1;
        auto exorcisedJack = s.manager.instances.value(jack);
        exorcisedJack.removing = false;
        s.exorcisedPlayerInstances.insert(jack, exorcisedJack);
        s.manager.instances.remove(jack);
        check(!s.manager.instances.contains(jack) && s.exorcisedPlayerInstances.contains(jack),
              "exorcised ally progress is represented in the session roster");
        s.config.values["bossWins"] = QJsonObject{{"Forneus", 1}};
        s.config.values["bossUnlocks"] = QJsonArray{"Forneus"};
        s.config.values["bossStreaks"] = QJsonObject{{hero, 4}};
        s.config.values["herobrineSightings"] = 2;
        ItemEffect pendingEffect;
        pendingEffect.kind = "condition";
        pendingEffect.condition = "poison";
        pendingEffect.target = "self";
        pendingEffect.nextBattle = true;
        pendingEffect.turns = 3;
        s.pendingItems[hero].append({"Checkpoint Remedy", pendingEffect});
        const auto checkpointXp = s.manager.instances.value(hero).experience;
        const auto checkpointHeroStats = s.manager.instances.value(hero).stats;
        const auto checkpointPixieXp = s.manager.instances.value(pixie).experience;
        const auto checkpointPixieStats = s.manager.instances.value(pixie).stats;
        const auto checkpointJack = s.exorcisedPlayerInstances.value(jack);
        s.manager.instances[hero].stats.hp = 1;
        s.manager.instances[hero].stats.mp = 0;
        check(s.captureCampaignCheckpoint("Forneus", &error), error);
        const auto checkpoint = s.config.values["checkpoint"].toObject();
        check(checkpoint["version"].toInt() == 2 && checkpoint.contains("instances") &&
              checkpoint.contains("assignedTeams") && checkpoint.contains("exorcisedInstances") &&
              checkpoint.contains("bossStreaks") && checkpoint.contains("herobrineSightings") &&
              checkpoint.contains("pendingItems"),
              "versioned checkpoint stores roster and all additional campaign snapshot fields");
        check(checkpoint["instances"].toArray().size() == 2 &&
              checkpoint["exorcisedInstances"].toArray().size() == 1,
              "checkpoint separates active player units from developed exorcised allies");
        const int checkpointHeroLevel = checkpointHeroStats.level;
        const int checkpointPixieLevel = checkpointPixieStats.level;
        const int checkpointJackLevel = checkpointJack.stats.level;
        const int checkpointJackXp = checkpointJack.experience;
        const int checkpointJackAttack = checkpointJack.stats.attack;
        const int checkpointJackMagic = checkpointJack.stats.magic;
        const auto checkpointUnlocks = s.config.values["commonEnemyUnlocks"].toArray();

        const auto recalledJack = s.summonAtDefaultPosition("JackFrost", &error);
        check(recalledJack == jack && s.manager.instances.value(recalledJack).experience == checkpointJackXp,
              "reinvoking an exorcised ally preserves its session progress and identity");
        auto &recalled = s.manager.instances[recalledJack];
        recalled.gainExperience(*jackDefinition, 1000000);
        auto changedUnlocks = checkpointUnlocks;
        changedUnlocks.append("Kodama");
        s.config.values["commonEnemyUnlocks"] = changedUnlocks;
        const auto kodama = s.summonAtDefaultPosition("Kodama", &error);
        check(!kodama.isEmpty(), error);
        auto *kodamaDefinition = s.catalog.find("Kodama");
        s.manager.instances[kodama].gainExperience(*kodamaDefinition, 1000000);
        s.config.values["bossWins"] = QJsonObject{{"Forneus", 3}, {"Matador", 1}};
        s.config.values["bossUnlocks"] = QJsonArray{"Forneus", "Matador"};
        s.config.values["bossStreaks"] = QJsonObject{{hero, 99}};
        s.config.values["herobrineSightings"] = 5;
        s.config.values["campaignStage"] = 7;
        s.assignedTeams[kodama] = 2;
        s.manager.instances[hero].gainExperience(*heroDefinition, 1000000);
        s.manager.instances[hero].stats.attack = 99;
        s.manager.instances[pixie].gainExperience(*pixieDefinition, 1000000);
        s.manager.instances[pixie].stats.hp = 1;
        s.pendingItems.clear();
        ItemEffect postCheckpointEffect;
        postCheckpointEffect.kind = "condition";
        postCheckpointEffect.condition = "fear";
        postCheckpointEffect.target = "everyone";
        postCheckpointEffect.nextBattle = true;
        s.pendingItems[kodama].append({"Unsaved Fear", postCheckpointEffect});

        check(s.save(&error), error);
        QFile persistedFile(dir.filePath("config.json"));
        check(persistedFile.open(QIODevice::ReadOnly), "campaign persistence fixture can inspect the disk file");
        const auto persisted = QJsonDocument::fromJson(persistedFile.readAll()).object();
        check(persisted["instances"].toArray() == checkpoint["instances"].toArray() &&
              persisted["commonEnemyUnlocks"].toArray() == checkpointUnlocks &&
              persisted["bossWins"].toObject() == checkpoint["bossWins"].toObject() &&
              persisted["herobrineSightings"].toInt() == 2,
              "ordinary save persists only the checkpoint, not post-checkpoint campaign progress");
        persistedFile.close();

        s.manager.instances[hero].stats.hp = 0;
        s.manager.instances[hero].experience += 500;
        check(s.restoreCampaignCheckpoint(&error), error);
        const auto restoredHero = s.manager.instances.value(hero);
        const auto restoredPixie = s.manager.instances.value(pixie);
        check(restoredHero.stats.hp == 1 && restoredHero.stats.mp == 0 &&
              restoredHero.stats.level == checkpointHeroLevel && restoredHero.experience == checkpointXp &&
              restoredHero.stats.attack == checkpointHeroStats.attack &&
              restoredHero.stats.magic == checkpointHeroStats.magic &&
              restoredHero.stats.defense == checkpointHeroStats.defense &&
              restoredHero.stats.speed == checkpointHeroStats.speed &&
              restoredHero.stats.luck == checkpointHeroStats.luck,
              "rollback restores exact Demi-Fiend HP, SP, level, XP, and permanent attributes");
        check(restoredPixie.stats.hp == checkpointPixieStats.hp && restoredPixie.stats.mp == checkpointPixieStats.mp &&
              restoredPixie.stats.level == checkpointPixieLevel && restoredPixie.experience == checkpointPixieXp &&
              restoredPixie.stats.attack == checkpointPixieStats.attack &&
              restoredPixie.stats.magic == checkpointPixieStats.magic &&
              restoredPixie.stats.defense == checkpointPixieStats.defense &&
              restoredPixie.stats.speed == checkpointPixieStats.speed &&
              restoredPixie.stats.luck == checkpointPixieStats.luck,
              "rollback restores exact ally resources, XP, level, and attributes");
        check(s.exorcisedPlayerInstances.contains(jack) &&
              s.exorcisedPlayerInstances.value(jack).stats.level == checkpointJackLevel &&
              s.exorcisedPlayerInstances.value(jack).experience == checkpointJackXp &&
              s.exorcisedPlayerInstances.value(jack).stats.attack == checkpointJackAttack &&
              s.exorcisedPlayerInstances.value(jack).stats.magic == checkpointJackMagic,
              "rollback restores the developed pre-checkpoint exorcised ally");
        check(s.config.values["bossWins"].toObject() == checkpoint["bossWins"].toObject() &&
              s.config.values["bossUnlocks"].toArray() == checkpoint["bossUnlocks"].toArray() &&
              s.config.values["bossStreaks"].toObject() == checkpoint["bossStreaks"].toObject() &&
              s.config.values["commonEnemyUnlocks"].toArray() == checkpointUnlocks &&
              s.config.values["herobrineSightings"].toInt() == 2 &&
              s.config.values["campaignStage"].toInt() == checkpoint["campaignStage"].toInt() &&
              s.assignedTeams.value(hero) == 1 && s.assignedTeams.value(pixie) == 1,
              "rollback restores boss, encounter, sightings, stage, and assigned-team state");
        check(s.pendingItems.value(hero).size() == 1 &&
              s.pendingItems.value(hero).first().name == "Checkpoint Remedy" &&
              s.pendingItems.value(hero).first().effect.condition == "poison" &&
              !s.pendingItems.contains(kodama),
              "rollback restores checkpoint-bound next-battle items and removes later items");
        check(!s.manager.instances.contains(kodama) && !s.config.values["commonEnemyUnlocks"].toArray().contains("Kodama"),
              "a demon unlocked after the checkpoint becomes locked and loses its active instance");
        auto unlockedAgain = s.config.values["commonEnemyUnlocks"].toArray();
        unlockedAgain.append("Kodama");
        s.config.values["commonEnemyUnlocks"] = unlockedAgain;
        const auto freshKodama = s.summonAtDefaultPosition("Kodama", &error);
        check(!freshKodama.isEmpty() && s.manager.instances.value(freshKodama).stats.level == kodamaDefinition->stats.level &&
              s.manager.instances.value(freshKodama).levelsGained == 0 &&
              s.manager.instances.value(freshKodama).experience == 0 &&
              s.manager.instances.value(freshKodama).stats.attack == kodamaDefinition->stats.attack &&
              s.manager.instances.value(freshKodama).stats.magic == kodamaDefinition->stats.magic,
              "reunlocking a post-checkpoint demon creates a fresh instance from its JSON definition");
        auto incompleteCheckpoint = checkpoint;
        incompleteCheckpoint.remove("bossStreaks");
        s.config.values["checkpoint"] = incompleteCheckpoint;
        const auto currentRosterSize = s.manager.instances.size();
        check(!s.restoreCampaignCheckpoint(&error) && error.contains("incompleto") &&
              s.manager.instances.size() == currentRosterSize,
              "an incomplete versioned checkpoint is rejected without replacing the live roster");
        auto unsupportedCheckpoint = checkpoint;
        unsupportedCheckpoint["version"] = 99;
        s.config.values["checkpoint"] = unsupportedCheckpoint;
        check(!s.restoreCampaignCheckpoint(&error) && error.contains("Checkpoint legado") &&
              s.manager.instances.size() == currentRosterSize,
              "an unsupported checkpoint version is rejected without silently loading its roster");
        auto missingStageCheckpoint = checkpoint;
        missingStageCheckpoint.remove("campaignStage");
        s.config.values["checkpoint"] = missingStageCheckpoint;
        check(!s.restoreCampaignCheckpoint(&error) && error.contains("Checkpoint v2 incompleto") &&
              s.manager.instances.size() == currentRosterSize,
              "a version-2 checkpoint missing campaign stage is rejected without partial restore");
        auto invalidTeamsCheckpoint = checkpoint;
        invalidTeamsCheckpoint["assignedTeams"] = QJsonObject{{hero, 3}};
        s.config.values["checkpoint"] = invalidTeamsCheckpoint;
        check(!s.restoreCampaignCheckpoint(&error) && error.contains("atribuição de equipe") &&
              s.manager.instances.size() == currentRosterSize,
              "a version-2 checkpoint with an invalid assigned team is rejected atomically");
        Service reloaded;
        check(reloaded.catalog.load(QStringLiteral(JACKFROST_SOURCE_DIR) + "/catalog/demons.json", &error) &&
              reloaded.config.load(&error) && reloaded.restoreSnapshots(&error), error);
        check(reloaded.manager.instances.value(hero).stats.level == checkpointHeroLevel &&
              reloaded.manager.instances.value(hero).stats.hp == 1 &&
              reloaded.manager.instances.value(hero).stats.mp == 0 &&
              reloaded.manager.instances.value(pixie).stats.level == checkpointPixieLevel &&
              reloaded.manager.instances.value(pixie).experience == checkpointPixieXp &&
              reloaded.exorcisedPlayerInstances.value(jack).stats.level == checkpointJackLevel &&
              reloaded.config.values["herobrineSightings"].toInt() == 2 &&
              reloaded.pendingItems.value(hero).size() == 1 &&
              reloaded.pendingItems.value(hero).first().effect.condition == "poison" &&
              reloaded.config.values["campaignStage"].toInt() == checkpoint["campaignStage"].toInt(),
              "reopening after unsaved progress reloads the durable checkpoint, including exorcised allies");
        std::cout << "Campaign checkpoint recovery passed\n";
        return 0;
    }
    if (test.startsWith("campaign-route-to-kagutsuchi")) {
        QString error;
        check(s.catalog.load(QStringLiteral(JACKFROST_SOURCE_DIR) + "/catalog/demons.json", &error), error);
        s.manager.limit = 8;
        s.config.values["desktopArena"] = false;
        check(s.initializeCampaign(&error), error);
        check(s.manager.instances.size() == 2 && !s.protagonistInstanceId().isEmpty(),
              "full route starts from the real fresh-campaign roster");
        const auto initialHero = s.manager.instances.value(s.protagonistInstanceId());
        check(initialHero.stats.level == 1 && initialHero.stats.hp == 30 && initialHero.stats.mp == 12,
              "full route starts Demi-Fiend at the requested level-1 30 HP / 12 MP profile");
        qputenv("DSP_CAMPAIGN_SIMULATION", "1");
        const quint32 campaignSeed = test.endsWith("seed-2") ? 0x13579bdfu :
            test.endsWith("seed-3") ? 0x2468ace1u : 0x4e4f4354u;
        quint32 randomState = campaignSeed;
        const auto roll = [&randomState](quint32 upper) {
            randomState = randomState * 1664525u + 1013904223u;
            return upper ? randomState % upper : 0u;
        };
        const auto playerParty = [&]() {
            QStringList ids;
            for (auto it = s.manager.instances.cbegin(); it != s.manager.instances.cend(); ++it)
                if (it->playerOwned && !it->removing && it->stats.hp > 0) ids.append(it.key());
            std::sort(ids.begin(), ids.end(), [&](const auto &a, const auto &b) {
                const auto &left = s.manager.instances.value(a);
                const auto &right = s.manager.instances.value(b);
                return left.species == right.species ? a < b : left.species < right.species;
            });
            return ids;
        };
        QSet<QString> battleSetupActors;
        QSet<QString> battleFocusActors;
        QSet<QString> enemyBuffedStages;
        QSet<QString> partyDebuffedStages;
        QHash<QString, int> bossDebuffStages;
        bool weaknessOpeningExploited = false;
        const auto choose = [&](const QString &actor) {
            const auto moves = s.battle.manualMoves();
            const auto *attacker = s.catalog.find(s.manager.instances.value(actor).species);
            dsp::CombatChoice best{"pass", actor};
            double bestScore = -1.;
            for (auto it = moves.cbegin(); it != moves.cend(); ++it) {
                if (it.key() == "pass") continue;
                const auto skill = attacker->skillDetails.value(it.key()).toObject();
                const auto effect = skill.value("effect").toString("damage");
                if (it.key() == "focus" && attacker->id == "DemiFiend" &&
                    !battleFocusActors.contains(actor) && moves.contains("lunge") &&
                    !moves.value("lunge").isEmpty()) {
                    const double score = 1.4 - skill.value("cost").toDouble() * 0.002;
                    if (score > bestScore) { bestScore = score; best = {it.key(), actor}; }
                    continue;
                }
                if (effect == "stage" && skill.value("delta").toInt() < 0 &&
                    (skill.value("stage").toString() == "attack" || skill.value("stage").toString() == "defense") &&
                    !it.value().isEmpty()) {
                    const auto stage = skill.value("stage").toString();
                    const int desiredStages = stage == "attack" ? 2 : 1;
                    if (bossDebuffStages.value(stage) < desiredStages) {
                        const double score = (stage == "attack" ? 5.0 : 3.8) -
                            skill.value("cost").toDouble() * 0.002;
                        if (score > bestScore) { bestScore = score; best = {it.key(), it.value().first()}; }
                    }
                    continue;
                }
                if (effect == "stage" && skill.value("delta").toInt() > 0 &&
                    (skill.value("stage").toString() == "attack" || skill.value("stage").toString() == "defense") &&
                    !battleSetupActors.contains(actor) && !it.value().isEmpty()) {
                    const double score = 1.35 - skill.value("cost").toDouble() * 0.002;
                    if (score > bestScore) { bestScore = score; best = {it.key(), it.value().first()}; }
                    continue;
                }
                if (effect == "revive" && !it.value().isEmpty()) {
                    const double score = 12.0 - skill.value("cost").toDouble() * 0.002;
                    if (score > bestScore) { bestScore = score; best = {it.key(), it.value().first()}; }
                    continue;
                }
                if (effect == "clearPositive" && !enemyBuffedStages.isEmpty() && !it.value().isEmpty()) {
                    const double score = 6.0 - skill.value("cost").toDouble() * 0.002;
                    if (score > bestScore) { bestScore = score; best = {it.key(), it.value().first()}; }
                    continue;
                }
                if (effect == "clearNegative" && !partyDebuffedStages.isEmpty() && !it.value().isEmpty()) {
                    const double score = 5.5 - skill.value("cost").toDouble() * 0.002;
                    if (score > bestScore) { bestScore = score; best = {it.key(), it.value().first()}; }
                    continue;
                }
                if (effect == "cleanse" && !it.value().isEmpty()) {
                    for (const auto &target : it.value()) {
                        const auto condition = s.battle.status(target);
                        if (!condition.isEmpty() && skill.value("statuses").toArray().contains(condition)) {
                            const double score = 8.0 - skill.value("cost").toDouble() * 0.002;
                            if (score > bestScore) { bestScore = score; best = {it.key(), target}; }
                        }
                    }
                    continue;
                }
                if (effect == "heal") {
                    for (const auto &target : it.value()) {
                        const auto unit = s.manager.instances.value(target);
                        const auto *definition = s.catalog.find(unit.species);
                        if (!definition) continue;
                        const int maximum = unit.maxHp(*definition);
                        const int missing = maximum - unit.stats.hp;
                        const bool protagonist = unit.species == "DemiFiend";
                        const int safePercent = protagonist ? 70 : 55;
                        if (maximum <= 0 || missing <= 0 || unit.stats.hp * 100 / maximum > safePercent) continue;
                        const int amount = dsp::simulation::healingAmount(maximum,
                            s.manager.instances.value(actor).stats.magic, skill.value("heal").toDouble());
                        const double score = (protagonist ? 8.0 : 5.5) +
                            4.0 * double(std::min(missing, amount)) / maximum;
                        if (score > bestScore) { bestScore = score; best = {it.key(), target}; }
                    }
                    continue;
                }
                if (effect != "damage") continue;
                const auto element = skill.value("element").toString("physical");
                const double power = skill.value("power").toDouble(it.key() == "physical" ? 1. : 0.);
                for (const auto &target : it.value()) {
                    const auto *defender = s.catalog.find(s.manager.instances.value(target).species);
                    if (!defender) continue;
                    const QString affinity = defender->elementalRules.value(element).toString("normal");
                    const double multiplier = affinity == "weak" ? 1.5 : affinity == "resist" ? 0.5 :
                        (affinity == "null" || affinity == "repel" || affinity == "drain") ? 0.0 : 1.0;
                    // Make a documented weakness the first choice when it
                    // yields a Press Turn; the previous 2.2 bonus tied with
                    // Rakunda on Forneus and lost the action to a debuff.
                    double score = power * multiplier + (affinity == "weak" ? 5.0 : 0.) -
                        skill.value("cost").toDouble() * 0.002;
                    const auto &user = s.manager.instances.value(actor);
                    const auto *userDefinition = s.catalog.find(user.species);
                    if (skill.value("hpPercent").toDouble() > 0. && userDefinition) {
                        const int maximum = user.maxHp(*userDefinition);
                        const double currentRatio = maximum > 0 ? double(user.stats.hp) / maximum : 0.;
                        const double hpCostPercent = skill.value("hpPercent").toDouble();
                        if (user.species == "DemiFiend") score -= 2.0;
                        else score -= currentRatio < 0.65 ? 2.0 : hpCostPercent * 0.008;
                    }
                    if (score > bestScore) { bestScore = score; best = {it.key(), target}; }
                }
            }
            return best;
        };

        int encounters = 0, commonVictories = 0, bossVictories = 0, bossAttempts = 0, retries = 0, recruits = 0;
        int intervalCommonBattles = 0, intervalBossAttempts = 0, intervalLosses = 0, intervalXp = 0;
        int intervalStartLevel = initialHero.stats.level;
        QHash<QString, int> intervalSkillUses;
        QString lastBoss;
        QString lastDefeatReason = QStringLiteral("no losses yet");
        QString failure;
        const auto intervalContext = [&]() {
            QString context = QString("common=%1 boss_attempts=%2 losses=%3 xp=%4 DF=Lv%5")
                .arg(intervalCommonBattles).arg(intervalBossAttempts).arg(intervalLosses).arg(intervalXp)
                .arg(s.manager.instances.value(s.protagonistInstanceId()).stats.level);
            QStringList partyNames;
            for (const auto &id : playerParty()) {
                const auto unit = s.manager.instances.value(id);
                partyNames.append(QString("%1(Lv%2 HP%3 SP%4)").arg(unit.species).arg(unit.stats.level)
                                  .arg(unit.stats.hp).arg(unit.stats.mp));
            }
            context += QString(" party=[%1] last_defeat={%2}")
                .arg(partyNames.join(','), lastDefeatReason);
            QStringList skills;
            for (auto it = intervalSkillUses.cbegin(); it != intervalSkillUses.cend(); ++it)
                skills.append(it.key() + ':' + QString::number(it.value()));
            std::sort(skills.begin(), skills.end());
            context += " skills=[" + skills.join(',') + ']';
            return context;
        };
        for (; !s.config.values["bossUnlocks"].toArray().contains("Kagutsuchi"); ++encounters) {
            QStringList party = playerParty();
            const auto hero = s.protagonistInstanceId();
            if (hero.isEmpty()) { failure = "Demi-Fiend absent after checkpoint restore"; break; }
            // Revisit the full unlocked compendium after every battle, not just
            // species defeated in the immediately preceding encounter.
            for (const auto &species : s.availableSpecies()) {
                if (species == "DemiFiend" || party.size() >= 4) continue;
                bool present = false;
                for (const auto &id : party)
                    present = present || s.manager.instances.value(id).species == species;
                if (present) continue;
                const auto ally = s.summonAtDefaultPosition(species, &error);
                if (!ally.isEmpty()) {
                    party.append(ally);
                    ++recruits;
                    std::cout << "campaign-recruit seed=" << campaignSeed << " species="
                              << species.toStdString() << " id=" << ally.toStdString() << '\n';
                }
            }
            if (!party.contains(hero)) party.prepend(hero);
            for (const auto &id : party) s.manager.instances[id].tactic = "manual";
            const auto upcomingBoss = s.nextBossTeam();
            const bool bossStreakReady = std::any_of(party.cbegin(), party.cend(), [&](const auto &id) {
                return s.config.values["bossStreaks"].toObject().value(id).toInt() >= s.BossThreshold;
            }) && !upcomingBoss.isEmpty();
            // Match the production boss gate exactly; no extra test-only level gate.
            const bool bossReady = bossStreakReady;
            if (bossReady) {
                QStringList prepParty;
                for (const auto &id : party) {
                    const auto unit = s.manager.instances.value(id);
                    prepParty.append(QString("%1(Lv%2 HP%3 SP%4)").arg(unit.species).arg(unit.stats.level)
                                     .arg(unit.stats.hp).arg(unit.stats.mp));
                }
                std::cout << "campaign-boss-prep seed=" << campaignSeed << " boss="
                          << s.nextBossTeam().join('+').toStdString() << " hero=Lv"
                          << s.manager.instances.value(hero).stats.level << " party=["
                          << prepParty.join(',').toStdString() << "]\n";
                const auto bossTeam = s.nextBossTeam();
                QSet<QString> relevantElements{"physical"};
                for (const auto &bossId : bossTeam) {
                    const auto *bossDefinition = s.catalog.find(bossId);
                    if (!bossDefinition) continue;
                    for (auto it = bossDefinition->skillDetails.cbegin();
                         it != bossDefinition->skillDetails.cend(); ++it) {
                        const auto detail = it.value().toObject();
                        if (detail.value("effect").toString("damage") == "damage")
                            relevantElements.insert(detail.value("element").toString());
                    }
                }
                auto candidates = s.availableSpecies();
                candidates.removeAll("DemiFiend");
                bool bossUsesStageBuff = false;
                for (const auto &bossId : bossTeam) {
                    const auto *bossDefinition = s.catalog.find(bossId);
                    if (!bossDefinition) continue;
                    for (auto it = bossDefinition->skillDetails.cbegin(); it != bossDefinition->skillDetails.cend(); ++it) {
                        const auto detail = it.value().toObject();
                        bossUsesStageBuff = bossUsesStageBuff ||
                            (detail.value("effect").toString() == "stage" && detail.value("delta").toInt() > 0);
                    }
                }
                const auto score = [&](const QString &id) {
                    const auto *definition = s.catalog.find(id);
                    if (!definition) return std::numeric_limits<int>::min();
                    const auto current = std::find_if(party.cbegin(), party.cend(), [&](const auto &member) {
                        return s.manager.instances.value(member).species == id;
                    });
                    const auto stats = current == party.cend()
                        ? definition->stats : s.manager.instances.value(*current).stats;
                    int value = 4 * stats.hp + 12 * (stats.attack + stats.magic) + 20 * stats.defense + 8 * stats.speed;
                    bool canHeal = false;
                    bool canRevive = false;
                    bool canDispel = false;
                    const int currentLevel = current == party.cend()
                        ? definition->stats.level : s.manager.instances.value(*current).stats.level;
                    for (auto it = definition->skillDetails.cbegin(); it != definition->skillDetails.cend(); ++it) {
                        const auto skillName = it.key();
                        if (!definition->skillUnlocked(skillName, currentLevel)) continue;
                        const auto effect = it.value().toObject().value("effect").toString();
                        canHeal = canHeal || effect == "heal";
                        canRevive = canRevive || effect == "revive";
                        canDispel = canDispel || effect == "clearPositive";
                    }
                    if (canHeal) value += 1200;
                    if (canRevive) value += 900;
                    if (bossUsesStageBuff && canDispel) value += 10000;
                    for (const auto &element : relevantElements) {
                        const auto rule = definition->elementalRules.value(element).toString("normal");
                        if (rule == "null" || rule == "repel" || rule == "drain") value += 1200;
                        else if (rule == "resist") value += 450;
                        else if (rule == "weak") value -= 700;
                    }
                    for (const auto &bossId : bossTeam) {
                        const auto *bossDefinition = s.catalog.find(bossId);
                        if (!bossDefinition) continue;
                        for (auto it = definition->skillDetails.cbegin(); it != definition->skillDetails.cend(); ++it) {
                            if (!definition->skillUnlocked(it.key(), currentLevel)) continue;
                            const auto detail = it.value().toObject();
                            if (detail.value("effect").toString("damage") != "damage") continue;
                            const auto element = detail.value("element").toString("physical");
                            const auto affinity = bossDefinition->elementalRules.value(element).toString("normal");
                            if (affinity == "weak") value += int(900 * detail.value("power").toDouble(1.));
                        }
                    }
                    return value;
                };
                QStringList saferCandidates;
                for (const auto &id : candidates) {
                    const auto *definition = s.catalog.find(id);
                    if (!definition) continue;
                    const bool vulnerable = std::any_of(relevantElements.cbegin(), relevantElements.cend(),
                        [&](const auto &element) {
                            return definition->elementalRules.value(element).toString("normal") == "weak";
                        });
                    if (!vulnerable) saferCandidates.append(id);
                }
                // When at least two usable demons avoid every documented boss
                // attack element, a smaller party is safer than filling a slot
                // with a weakness the boss can exploit for Press Turn.
                if (saferCandidates.size() >= 2) candidates = saferCandidates;
                std::sort(candidates.begin(), candidates.end(), [&](const auto &a, const auto &b) {
                    const int aScore = score(a), bScore = score(b);
                    return aScore == bScore ? a < b : aScore > bScore;
                });
                QStringList rankedCandidates;
                for (const auto &id : candidates)
                    rankedCandidates.append(QString("%1:%2%3").arg(id).arg(score(id))
                        .arg(s.catalog.find(id)->elementalRules.value("ice").toString("normal") == "weak"
                            ? QStringLiteral("(ice-weak)") : QString{}));
                std::cout << "campaign-boss-candidates seed=" << campaignSeed << " boss="
                          << s.nextBossTeam().join('+').toStdString() << " ranked=["
                          << rankedCandidates.join(',').toStdString() << "]\n";
                if (candidates.size() > 3) candidates = candidates.mid(0, 3);
                QStringList keep;
                for (const auto &id : party)
                    if (id != hero && candidates.contains(s.manager.instances.value(id).species)) keep.append(id);
                for (const auto &id : party) {
                    if (id == hero || keep.contains(id)) continue;
                    if (!s.execute({"exorcise", id}).ok) continue;
                    for (int tick = 0; tick < 10 && s.manager.instances.contains(id); ++tick)
                        s.manager.advance(2.5);
                }
                for (const auto &species : candidates) {
                    if (keep.size() >= 3) break;
                    bool alreadyKept = false;
                    for (const auto &id : keep)
                        alreadyKept = alreadyKept || s.manager.instances.value(id).species == species;
                    if (alreadyKept) continue;
                    const auto id = s.summonAtDefaultPosition(species, &error);
                    if (!id.isEmpty()) {
                        s.manager.instances[id].tactic = "manual";
                        keep.append(id);
                    }
                }
                party = playerParty();
                if (!party.contains(hero)) party.prepend(hero);
                // The production turn controller rotates the side cursor. Put
                // a legal healer just before Demi-Fiend so a post-boss-area
                // recovery action can resolve before another protagonist hit.
                const auto healer = std::find_if(party.cbegin(), party.cend(), [&](const auto &id) {
                    if (id == hero) return false;
                    const auto unit = s.manager.instances.value(id);
                    const auto *definition = s.catalog.find(unit.species);
                    if (!definition) return false;
                    for (auto it = definition->skillDetails.cbegin(); it != definition->skillDetails.cend(); ++it)
                        if (definition->skillUnlocked(it.key(), unit.stats.level) &&
                            it.value().toObject().value("effect").toString() == "heal") return true;
                    return false;
                });
                if (healer != party.cend()) {
                    const auto healerId = *healer;
                    QStringList ordered;
                    for (const auto &id : party)
                        if (id != hero && id != healerId) ordered.append(id);
                    const auto firstAttacker = ordered.isEmpty() ? QString{} : ordered.takeFirst();
                    QStringList turnOrder;
                    if (!firstAttacker.isEmpty()) turnOrder.append(firstAttacker);
                    turnOrder.append(healerId);
                    if (party.contains(hero)) turnOrder.append(hero);
                    turnOrder.append(ordered);
                    party = turnOrder;
                }
                QStringList selectedParty;
                for (const auto &id : party) {
                    const auto unit = s.manager.instances.value(id);
                    const auto *definition = s.catalog.find(unit.species);
                    selectedParty.append(QString("%1(Lv%2,ice=%3)").arg(unit.species).arg(unit.stats.level)
                        .arg(definition ? definition->elementalRules.value("ice").toString("normal")
                                        : QStringLiteral("missing")));
                }
                std::cout << "campaign-boss-party seed=" << campaignSeed << " selected=["
                          << selectedParty.join(',').toStdString() << "]\n";
            }
            if (party.size() > 4 || party.size() - 1 > 3) {
                failure = "player party exceeded Demi-Fiend plus three summoned demons";
                break;
            }
            QStringList enemyIds, encounterNames;
            if (!bossReady) {
                const int capacity = s.manager.effectiveLimit() - int(s.manager.instances.size());
                if (capacity <= 0) { failure = "no opponent slots remain"; break; }
                QStringList available;
                const auto unlockedBosses = s.config.values["bossUnlocks"].toArray();
                for (const auto &id : s.catalog.ids())
                    if (id != "DemiFiend" && (!s.bossSpecies.contains(id) || unlockedBosses.contains(id)))
                        available.append(id);
                const int stage = s.config.values.value("campaignStage").toInt(0);
                const int level = s.manager.instances.value(hero).stats.level;
                const int unlockedSpecies = s.unlockedDemonSpeciesCount();
                const int maximum = dsp::simulation::encounterGroupMaximum(unlockedSpecies, capacity);
                const int count = dsp::simulation::encounterGroupSize(unlockedSpecies, capacity, roll(maximum));
                std::cout << "campaign-encounter seed=" << campaignSeed << " encounter=" << encounters
                          << " stage=" << stage << " unlocked=" << unlockedSpecies
                          << " opponents=" << count << '\n';
                encounterNames = dsp::simulation::encounterParty(s.catalog, available, level, count, roll, stage);
                if (encounterNames.isEmpty()) { failure = QString("empty encounter pool at stage %1").arg(stage); break; }
                for (const auto &species : encounterNames) {
                    const auto id = s.manager.summon(species, {} , &error);
                    if (id.isEmpty()) { failure = "enemy summon failed: " + error; break; }
                    s.manager.instances[id].playerOwned = false;
                    enemyIds.append(id);
                }
                if (!failure.isEmpty()) break;
            }
            if (!s.battle.setRandom([&roll](quint32 upper) { return roll(upper); })) {
                failure = "seeded battle RNG could not be installed"; break;
            }
            if (bossReady && intervalBossAttempts >= 10) {
                failure = QString("diagnostic budget exceeded before attempt 11 against %1; %2")
                    .arg(s.nextBossTeam().join('+'), intervalContext());
                break;
            }
            if (!bossReady && intervalCommonBattles >= 100) {
                failure = QString("diagnostic budget exceeded after 100 common battles before %1; %2")
                    .arg(s.nextBossTeam().isEmpty() ? QStringLiteral("next boss unlock") : s.nextBossTeam().join('+'),
                         intervalContext());
                break;
            }
            if (!s.startBattle(party, enemyIds, &error)) { failure = "startBattle: " + error; break; }
            const int battleStartHeroLevel = s.manager.instances.value(hero).stats.level;
            const int battleStartHeroHp = s.manager.instances.value(hero).stats.hp;
            battleSetupActors.clear();
            battleFocusActors.clear();
            enemyBuffedStages.clear();
            partyDebuffedStages.clear();
            bossDebuffStages.clear();
            weaknessOpeningExploited = false;
            const bool isBoss = !s.encounterBossId.isEmpty();
            if (isBoss) {
                lastBoss = s.encounterBossSpecies;
                ++bossAttempts;
                ++intervalBossAttempts;
            } else ++intervalCommonBattles;
            QHash<QString, int> enemyLevels;
            QHash<QString, int> bossHpAtStart;
            for (const auto &id : s.encounterSecond)
                if (s.manager.instances.contains(id)) {
                    enemyLevels.insert(id, s.manager.instances.value(id).stats.level);
                    if (isBoss) bossHpAtStart.insert(id, s.manager.instances.value(id).stats.hp);
                }
            QStringList battleActionLog;
            QStringList bossImpactLog;
            int actions = 0;
            for (int tick = 0; tick < 5000 && (s.battle.active() || s.battle.busy()); ++tick) {
                if (s.battle.active() && !s.battle.busy()) {
                    std::optional<dsp::CombatChoice> manual;
                    if (s.battle.awaitingManual()) manual = choose(s.battle.currentActor());
                    const auto event = s.battle.step(manual);
                    if (!event.actor.isEmpty()) {
                        ++actions;
                        const auto actorSpecies = s.manager.instances.value(event.actor).species;
                        const auto targetSpecies = s.manager.instances.contains(event.target)
                            ? s.manager.instances.value(event.target).species : QStringLiteral("?");
                        battleActionLog.append(actorSpecies + "." + event.skill + "->" + targetSpecies);
                        if (s.manager.instances.contains(event.actor) &&
                            s.catalog.find(s.manager.instances.value(event.actor).species)) {
                            const auto skill = s.catalog.find(s.manager.instances.value(event.actor).species)
                                ->skillDetails.value(event.skill).toObject();
                            if (skill.value("effect").toString("damage") == "damage" &&
                                s.manager.instances.contains(event.target)) {
                                const auto element = skill.value("element").toString("physical");
                                const auto *defender = s.catalog.find(s.manager.instances.value(event.target).species);
                                if (defender && defender->elementalRules.value(element).toString("normal") == "weak")
                                    weaknessOpeningExploited = true;
                            }
                            if (skill.value("effect").toString() == "stage" && skill.value("delta").toInt() < 0)
                                battleSetupActors.insert(event.actor);
                            if (s.manager.instances.value(event.actor).playerOwned &&
                                skill.value("effect").toString() == "stage" && skill.value("delta").toInt() < 0)
                                bossDebuffStages[skill.value("stage").toString()] =
                                    std::min(4, bossDebuffStages.value(skill.value("stage").toString()) + 1);
                            if (event.skill == "focus") battleFocusActors.insert(event.actor);
                            if (s.manager.instances.value(event.actor).playerOwned) {
                                ++intervalSkillUses[event.skill];
                                const auto effect = skill.value("effect").toString();
                                if (effect == "clearPositive") enemyBuffedStages.clear();
                                if (effect == "clearNegative") partyDebuffedStages.clear();
                            } else if (skill.value("effect").toString() == "stage") {
                                const auto stat = skill.value("stage").toString();
                                if (skill.value("delta").toInt() > 0) enemyBuffedStages.insert(stat);
                                if (skill.value("delta").toInt() < 0) partyDebuffedStages.insert(stat);
                            }
                        }
                    }
                }
                s.manager.advance(2.5);
                if (const auto impact = s.battle.advance(); impact && isBoss)
                    bossImpactLog.append(QString("%1:%2:%3%4")
                        .arg(impact->skill, impact->target)
                        .arg(impact->damage)
                        .arg(impact->missed ? QStringLiteral("miss") : QString{}));
                if (!s.battle.active()) {
                    const auto levelUps = s.battle.levelUpPending();
                    const auto celebrations = s.battle.postBattlePending();
                    for (const auto &id : levelUps) s.battle.completeLevelUp(id);
                    for (const auto &id : celebrations) s.battle.completeLevelUp(id);
                    if (s.battle.drawPresentationPending()) s.battle.completeDraw();
                }
            }
            for (const auto &id : s.battle.levelUpPending()) s.battle.completeLevelUp(id);
            for (const auto &id : s.battle.postBattlePending()) s.battle.completeLevelUp(id);
            if (s.battle.drawPresentationPending()) s.battle.completeDraw();
            if (s.battle.active() || s.battle.busy() || actions == 0) {
                failure = QString("battle did not resolve at encounter %1 (boss=%2 active=%3 busy=%4 actions=%5 turn=%6 result=%7)")
                    .arg(encounters).arg(isBoss).arg(s.battle.active()).arg(s.battle.busy()).arg(actions)
                    .arg(s.battle.turn()).arg(s.battle.result());
                for (const auto &id : party)
                    if (s.manager.instances.contains(id))
                        failure += QString("; ally=%1 Lv%2 HP%3 MP%4")
                            .arg(s.manager.instances.value(id).species)
                            .arg(s.manager.instances.value(id).stats.level)
                            .arg(s.manager.instances.value(id).stats.hp)
                            .arg(s.manager.instances.value(id).stats.mp);
                for (const auto &id : s.encounterSecond)
                    if (s.manager.instances.contains(id))
                        failure += QString("; foe=%1 Lv%2 HP%3")
                            .arg(s.manager.instances.value(id).species)
                            .arg(s.manager.instances.value(id).stats.level)
                            .arg(s.manager.instances.value(id).stats.hp);
                break;
            }
            const bool playerWon = s.battle.result() == "Time A venceu";
            QStringList defeatedCommon;
            for (const auto &id : s.encounterSecond)
                if (s.encounterSpeciesById.contains(id)) defeatedCommon.append(s.encounterSpeciesById.value(id));
            const bool protagonistDefeated = s.manager.instances.value(hero).stats.hp <= 0 || s.battle.wasDefeated(hero);
            if (isBoss) {
                const auto currentHero = s.manager.instances.value(hero);
                QStringList remainingBosses;
                for (const auto &id : s.encounterSecond)
                    if (s.manager.instances.contains(id)) {
                        const auto unit = s.manager.instances.value(id);
                        remainingBosses.append(QString("%1(Lv%2 HP%3 SP%4)").arg(unit.species).arg(unit.stats.level)
                                               .arg(unit.stats.hp).arg(unit.stats.mp));
                    }
                std::cout << "campaign-boss-attempt seed=" << campaignSeed << " boss=" << lastBoss.toStdString()
                          << " hero_id=" << hero.toStdString() << " start=Lv" << battleStartHeroLevel << ':'
                          << battleStartHeroHp << " end=Lv" << currentHero.stats.level << ":" << currentHero.stats.hp
                          << " received=" << s.battle.reports.value(hero).received
                          << " result=" << s.battle.result().toStdString()
                          << " boss_units=[" << remainingBosses.join(',').toStdString() << "] actions="
                          << battleActionLog.join(',').toStdString() << " impacts=["
                          << bossImpactLog.join(',').toStdString() << "] initial_hp=[";
                QStringList startingBosses;
                for (auto it = bossHpAtStart.cbegin(); it != bossHpAtStart.cend(); ++it)
                    startingBosses.append(it.key() + ":" + QString::number(it.value()));
                std::cout << startingBosses.join(',').toStdString() << "]\n";
            }
            if (protagonistDefeated) {
                ++retries;
                ++intervalLosses;
                lastDefeatReason = QString("Demi-Fiend KO; result=%1; received=%2; status=%3; opponent=%4")
                    .arg(s.battle.result()).arg(s.battle.reports.value(hero).received)
                    .arg(s.battle.status(hero).isEmpty() ? QStringLiteral("none") : s.battle.status(hero))
                    .arg(isBoss ? lastBoss : [&]() {
                        QStringList names;
                        for (const auto &id : s.encounterSecond)
                            if (s.encounterSpeciesById.contains(id)) names.append(s.encounterSpeciesById.value(id));
                        return names.join(',');
                    }());
                if (!s.restoreCampaignCheckpoint(&error)) {
                    failure = "checkpoint restore failure: " + error; break;
                }
                intervalXp = 0;
                intervalStartLevel = s.manager.instances.value(s.protagonistInstanceId()).stats.level;
                continue;
            }
            if (!playerWon) {
                ++intervalLosses;
                lastDefeatReason = QString("party loss without Demi-Fiend defeat; result=%1; opponents=%2")
                    .arg(s.battle.result(), s.encounterSpeciesById.values().join(','));
            }
            if (playerWon) {
                int defeatedLevelTotal = 0;
                int defeatedCount = 0;
                for (const auto &id : s.encounterSecond) {
                    if (!s.battle.wasDefeated(id) || !enemyLevels.contains(id)) continue;
                    defeatedLevelTotal += std::max(1, enemyLevels.value(id));
                    ++defeatedCount;
                }
                intervalXp += dsp::simulation::battleExperienceReward(
                    defeatedLevelTotal, defeatedCount,
                    std::max(1, battleStartHeroLevel), isBoss);
            }
            const int stageBeforeVictory = s.config.values.value("campaignStage").toInt(0);
            s.finishBossProgress();
            if (isBoss && playerWon) {
                ++bossVictories;
                const int stageAfterVictory = dsp::simulation::campaignStageAfterBoss(
                    stageBeforeVictory, lastBoss);
                if (stageAfterVictory > stageBeforeVictory)
                    check(s.captureCampaignCheckpoint(lastBoss, &error), error);
                const int levelEnd = s.manager.instances.value(s.protagonistInstanceId()).stats.level;
                std::cout << "campaign-interval seed=" << campaignSeed << " boss=" << lastBoss.toStdString()
                          << " level=" << intervalStartLevel << "->" << levelEnd
                          << " common_battles=" << intervalCommonBattles
                          << " boss_attempts=" << intervalBossAttempts << " xp=" << intervalXp
                          << " losses=" << intervalLosses << " skills=";
                QStringList skillNames = intervalSkillUses.keys();
                skillNames.sort();
                for (const auto &skill : skillNames)
                    std::cout << skill.toStdString() << ':' << intervalSkillUses.value(skill) << ',';
                std::cout << " party=";
                for (const auto &id : playerParty())
                    std::cout << s.manager.instances.value(id).species.toStdString() << ',';
                std::cout << '\n';
                intervalCommonBattles = intervalBossAttempts = intervalLosses = intervalXp = 0;
                intervalStartLevel = levelEnd;
                intervalSkillUses.clear();
            } else if (playerWon) {
                ++commonVictories;
            }
            s.cleanupEncounterOpponents();
            if (playerWon && !isBoss) {
                for (const auto &species : defeatedCommon) {
                    const auto *definition = s.catalog.find(species);
                    if (!definition || !s.availableSpecies().contains(definition->id) ||
                        playerParty().size() >= 4 || s.manager.instances.size() >= s.manager.effectiveLimit()) continue;
                    bool alreadyAlive = false;
                    for (const auto &ally : playerParty())
                        alreadyAlive = alreadyAlive || s.manager.instances.value(ally).species == definition->id;
                    if (alreadyAlive) continue;
                    const auto ally = s.summonAtDefaultPosition(definition->id, &error);
                    if (!ally.isEmpty()) { s.manager.instances[ally].tactic = "manual"; ++recruits; }
                }
            }
            dsp::simulation::recover(s.manager, s.catalog, 120.0,
                [](const QString &) { return false; }, [](const QString &) {});
        }
        std::cout << "campaign-route seed=" << campaignSeed << " encounters=" << encounters
                  << " common_wins=" << commonVictories << " boss_wins=" << bossVictories
                  << " boss_attempts=" << bossAttempts << " retries=" << retries << " stage="
                  << s.config.values.value("campaignStage").toInt() << " recruits=" << recruits << " unlocks="
                  << s.config.values["commonEnemyUnlocks"].toArray().size() << " last_boss="
                  << lastBoss.toStdString() << " Kagutsuchi="
                  << s.config.values["bossUnlocks"].toArray().contains("Kagutsuchi")
                  << " last_defeat=" << lastDefeatReason.toStdString()
                  << (failure.isEmpty() ? "" : " failure=" + failure.toStdString()) << '\n';
        check(failure.isEmpty(), failure.toUtf8().constData());
        check(s.config.values["bossUnlocks"].toArray().contains("Kagutsuchi"),
              "fixed-seed campaign reaches the original final boss Kagutsuchi");
        return 0;
    }
    if (test == "common-enemy-compendium") {
        QString startupError;
        const auto catalogPath = QStringLiteral(JACKFROST_SOURCE_DIR) + "/catalog/demons.json";
        check(s.catalog.load(catalogPath, &startupError), startupError);
        s.manager.limit = s.config.values.value("limit").toInt(8);
        check(s.initializeCampaign(&startupError), startupError);
        check(!s.availableSpecies().contains("Steve"),
              "ordinary enemies remain locked before a common-enemy victory");
        const auto steve = s.manager.summon("Steve", QPoint(400, 120));
        check(!steve.isEmpty(), "test creates a common enemy instance");
        s.manager.instances[steve].playerOwned = false;
        s.config.values["desktopArena"] = false;
        const auto defeatCommonEnemy = [&](const QString &enemyId) {
            const auto heroId = s.protagonistInstanceId();
            auto &hero = s.manager.instances[heroId];
            hero.tactic = "manual";
            hero.stats.hp = 9999;
            hero.stats.attack = 999;
            hero.stats.speed = 999;
            auto &enemy = s.manager.instances[enemyId];
            enemy.playerOwned = false;
            enemy.stats.hp = 1;
            enemy.stats.attack = 1;
            enemy.stats.magic = 1;
            enemy.stats.speed = 1;
            check(s.startBattle({heroId}, {enemyId}, &startupError), startupError);
            for (int tick = 0; tick < 300 &&
                 (s.battle.active() || s.battle.busy()); ++tick) {
                if (s.battle.active() && !s.battle.busy()) {
                    if (s.battle.awaitingManual()) {
                        const auto moves = s.battle.manualMoves();
                        check(moves.value("physical").contains(enemyId),
                              "Demi-Fiend can target the common enemy with physical");
                        s.battle.step(dsp::CombatChoice{"physical", enemyId});
                    } else {
                        s.battle.step();
                    }
                }
                s.manager.advance(.35);
                s.battle.advance();
                if (!s.battle.active()) {
                    for (const auto &id : s.battle.levelUpPending().values()) s.battle.completeLevelUp(id);
                    for (const auto &id : s.battle.postBattlePending().values()) s.battle.completeLevelUp(id);
                }
            }
            check(!s.battle.active() && s.battle.wasDefeated(enemyId) &&
                      s.battle.result() == "Time A venceu",
                  "common enemy is defeated in a real campaign battle");
        };
        defeatCommonEnemy(steve);
        s.recordCommonEnemyDefeats({steve}, false);
        check(!s.config.values["commonEnemyUnlocks"].toArray().contains("Steve"),
              "a loss or draw does not register the common enemy");
        s.recordCommonEnemyDefeats({steve}, true);
        check(s.config.values["commonEnemyUnlocks"].toArray().contains("Steve"),
              "a defeated common enemy is persisted in the compendium ledger");
        check(s.availableSpecies().contains("Steve"),
              "a defeated, level-eligible enemy becomes available in the catalog");
        s.recordCommonEnemyDefeats({steve}, true);
        const auto commonUnlocks = s.config.values["commonEnemyUnlocks"].toArray();
        int steveEntries = 0;
        for (const auto &entry : commonUnlocks) steveEntries += entry.toString() == "Steve";
        check(steveEntries == 1,
              "repeat victories do not duplicate a compendium entry");
        check(!s.availableSpecies().contains("Dionysus"),
              "a common victory does not bypass the protagonist level gate");
        check(s.restoreCampaignCheckpoint(&startupError), startupError);
        check(!s.availableSpecies().contains("Steve"),
              "restoring the previous checkpoint rolls back later common unlocks");
        const auto persistedSteve = s.manager.summon("Steve", QPoint(400, 120));
        check(!persistedSteve.isEmpty(), "test recreates a common enemy for a later checkpoint");
        defeatCommonEnemy(persistedSteve);
        s.recordCommonEnemyDefeats({persistedSteve}, true);
        check(s.captureCampaignCheckpoint("Thor", &startupError), startupError);
        s.config.values["commonEnemyUnlocks"] = QJsonArray{};
        check(s.restoreCampaignCheckpoint(&startupError), startupError);
        check(s.availableSpecies().contains("Steve"),
              "a later boss checkpoint preserves previously registered common species");
        std::cout << "Common enemy compendium regression passed\n";
        return 0;
    }
    if (test == "campaign-starter-headless") {
        QString startupError;
        const auto catalogPath = QStringLiteral(JACKFROST_SOURCE_DIR) + "/catalog/demons.json";
        check(s.catalog.load(catalogPath, &startupError), startupError);
        s.manager.limit = s.config.values.value("limit").toInt(8);
        check(s.initializeCampaign(&startupError), startupError);
        check(s.manager.instances.size() == 2, "fresh headless campaign has Demi-Fiend and Pixie");
        const auto hero = s.protagonistInstanceId();
        check(!hero.isEmpty() && s.manager.instances.value(hero).stats.level == 1 &&
              s.manager.instances.value(hero).stats.hp == 30 &&
              s.manager.instances.value(hero).stats.mp == 12,
              "fresh campaign Demi-Fiend starts at level 1 with 30 HP and 12 MP");
        QString pixie;
        for (auto it = s.manager.instances.cbegin(); it != s.manager.instances.cend(); ++it)
            if (it->species == "Pixie") pixie = it.key();
        check(!hero.isEmpty() && !pixie.isEmpty(), "starter instances exist");
        check(s.assignedTeams.value(pixie) == 1, "starter Pixie is assigned to Time A");
        check(s.availableSpecies() == QStringList{"DemiFiend", "Pixie"},
              "fresh headless summon list contains only protagonist and Pixie");
        bool checkpointHasBoth = false;
        int checkpointCharacters = 0;
        for (const auto &snapshot : s.config.values["checkpoint"].toObject()["instances"].toArray()) {
            ++checkpointCharacters;
            const auto species = snapshot.toObject()["species"].toString();
            checkpointHasBoth = checkpointHasBoth || species == "Pixie";
        }
        check(checkpointHasBoth && checkpointCharacters == 2,
              "initial headless checkpoint stores both player characters");
        check(s.initializeCampaign(&startupError) && s.manager.instances.size() == 2,
              "campaign initialization does not duplicate starter Pixie");
        std::cout << checks << " starter campaign checks passed\n";
        return 0;
    }
    if (test == "campaign-protagonist") {
        qunsetenv("DSP_BENCHMARK_CONTROLLED");
        QString startupError;
        const bool started = s.start(&startupError);
        check(started, startupError);
        for (auto *timer : s.findChildren<QTimer *>(QString(), Qt::FindDirectChildrenOnly)) timer->stop();
        check(s.manager.instances.size() == 2, "fresh campaign starts with Demi-Fiend and Pixie");
        const QString hero = s.protagonistInstanceId();
        check(!hero.isEmpty() && s.manager.instances.value(hero).species == "DemiFiend",
              "the initial character is Demi-Fiend");
        QString pixie;
        for (auto it = s.manager.instances.cbegin(); it != s.manager.instances.cend(); ++it)
            if (it->species == "Pixie") pixie = it.key();
        check(!pixie.isEmpty() && s.manager.instances.value(pixie).stats.hp > 0 &&
                  s.assignedTeams.value(pixie) == 1,
              "starter Pixie is alive and assigned to the player team");
        check(s.availableSpecies() == QStringList{"DemiFiend", "Pixie"},
              "the fresh summon list contains the protagonist and starter Pixie");
        check(s.unlockedDemonSpeciesCount() == 1, "starter Pixie counts, Demi-Fiend does not");
        bool checkpointHasPixie = false;
        for (const auto &snapshot : s.config.values["checkpoint"].toObject()["instances"].toArray())
            checkpointHasPixie = checkpointHasPixie || snapshot.toObject()["species"].toString() == "Pixie";
        check(checkpointHasPixie, "initial checkpoint preserves the starter Pixie");
        check(s.config.values.value("campaignStage").toInt(-1) == 0,
              "a new campaign starts in the Hospital encounter stage");
        check(!s.execute({"summon", "Dionysus"}).ok, "level-44 character is locked at a fresh checkpoint");
        check(!s.execute({"summon", "DemiFiend"}).ok, "the protagonist cannot be duplicated");
        check(!s.execute({"exorcise", hero}).ok, "the protagonist cannot be exorcised manually");

        check(!s.availableSpecies().contains("Steve"),
              "a crossover demon stays locked until a common-enemy victory is recorded");
        // The isolated fixture represents a Steve already defeated by the
        // player before this boss checkpoint was saved.
        s.config.values["commonEnemyUnlocks"] = QJsonArray{QStringLiteral("Steve")};
        s.config.values["bossWins"] = QJsonObject{{"Thor", 1}};
        s.config.values["bossUnlocks"] = QJsonArray{QStringLiteral("Thor")};
        check(s.unlockedDemonSpeciesCount() == 3, "three distinct unlocked allies permit four enemies");
        check(s.captureCampaignCheckpoint("Thor", &startupError), startupError);
        check(s.config.values.value("campaignStage").toInt(-1) == 3 &&
              s.config.values["checkpoint"].toObject().value("campaignStage").toInt(-1) == 3,
              "original boss checkpoint persists the unlocked regional stage");
        // Checkpoint v2 requires campaignStage. Legacy migration is covered
        // separately by campaign-checkpoint-recovery.
        const QPoint checkpointPosition = s.manager.instances.value(hero).position;
        check(s.availableSpecies().contains("Steve"), "a defeated low-level crossover unlocks after a boss checkpoint");
        check(!s.availableSpecies().contains("Dionysus"), "checkpoint does not unlock a level-44 character early");
        const QString ally = s.summonAtDefaultPosition("Steve");
        check(!ally.isEmpty(), "a level-1 ally is summonable after the first checkpoint");
        check(!s.handleTeamMenu(hero, "team2").ok,
              "the team editor cannot assign Demi-Fiend to team 2");
        const QString enemy = s.manager.summon("Dionysus", QPoint(450, 150));
        check(!enemy.isEmpty(), "test can create a level-44 opposing encounter directly");
        s.manager.instances[enemy].playerOwned = false;
        s.config.values["desktopArena"] = false;
        check(s.startBattle({ally}, {hero, enemy}, &startupError), startupError);
        check(s.battle.encounterTeam(hero) == 1 && s.battle.encounterTeam(enemy) == 2,
              "Demi-Fiend is moved to the player side and never fights on team 2");

        const auto checkpointXp = s.manager.instances.value(hero).experience;
        auto *heroWindow = s.windows.value(hero);
        check(heroWindow && bool(heroWindow->onMoved), "protagonist desktop window and drag callback exist");
        // Simulate the native window being left at a stale corner while its
        // cached requested position still equals the checkpoint coordinate.
        heroWindow->move(QPoint(0, 0));
        s.manager.instances[hero].experience = checkpointXp + 500;
        s.manager.instances[hero].position = QPoint(-10000, -10000);
        s.manager.instances[hero].stats.hp = 0;
        s.manager.instances[enemy].stats.hp = 0;
        s.advanceBattle();
        check(!s.battle.active(), "protagonist defeat ends the encounter");
        check(s.config.values.value("campaignStage").toInt(-1) == 3,
              "valid checkpoint restores the saved campaign stage");
        check(s.protagonistInstanceId() == hero && s.manager.instances.value(hero).stats.hp > 0,
              "protagonist is restored from the last boss checkpoint");
        check(s.manager.instances.value(hero).experience == checkpointXp,
              "experience gained after the checkpoint is lost on protagonist defeat");
        const auto *heroDefinition = s.catalog.find("DemiFiend");
        const QPoint restoredPosition = OverlayWidget::constrainPosition(
            checkpointPosition, nullptr, heroDefinition->viewportScale);
        check(s.manager.instances.value(hero).position == restoredPosition,
              "checkpoint position is restored inside the active desktop bounds");
        check(heroWindow->pos() + heroWindow->canvasOriginOffset() == restoredPosition,
              "native overlay cache is forcibly synchronized to checkpoint position");
        const QPoint draggedPosition = OverlayWidget::constrainPosition(
            restoredPosition + QPoint(80, 40), nullptr, heroDefinition->viewportScale);
        heroWindow->onMoved(draggedPosition - heroWindow->canvasOriginOffset());
        s.syncWindows();
        check(s.manager.instances.value(hero).position == draggedPosition &&
                  heroWindow->pos() + heroWindow->canvasOriginOffset() == draggedPosition,
              "drag after checkpoint restore persists without snapping back");
        check(!s.manager.instances.contains(ally) && !s.manager.instances.contains(enemy),
              "post-checkpoint party changes and encounter opponents are rolled back");
        bool restoredPixie = false;
        for (auto it = s.manager.instances.cbegin(); it != s.manager.instances.cend(); ++it)
            restoredPixie = restoredPixie || (it->species == "Pixie" && it->stats.hp > 0 &&
                                               s.assignedTeams.value(it.key()) == 1);
        check(restoredPixie, "checkpoint defeat restores Pixie as a living player ally");
        check(s.config.values["bossWins"].toObject().value("Thor").toInt() == 1 &&
                  s.config.values["checkpointBoss"].toString() == "Thor",
              "boss progress returns to the saved checkpoint");
        std::cout << "Campaign protagonist/checkpoint regression passed\n";
        return 0;
    }
    if (formation || boss || visibility) {
        QString startupError;
        check(s.start(&startupError), startupError);
        for(auto *timer:s.findChildren<QTimer *>(QString(),Qt::FindDirectChildrenOnly))timer->stop();
        check(s.manager.instances.isEmpty(),"controlled startup has no unrelated characters");
        if (test == "boss-progression") {
            // Validate the production boss roster before loading the small fixture.
            QHash<QString, int> appearances;
            int appearanceCount = 0;
            for (const auto &team : s.bossEncounters) {
                check(!team.isEmpty(), "boss appearance has a member");
                appearanceCount += team.size();
                for (const auto &species : team) {
                    check(QFileInfo::exists(QDir(QStringLiteral(JACKFROST_SOURCE_DIR))
                                                .filePath("catalog/characters/" + species + ".json")),
                          "boss appearance resolves to a character definition");
                    ++appearances[species];
                }
            }
            check(appearanceCount == 76 && appearances.size() == 67,
                  "current DSP boss appearance data resolves all species");
            for (const auto &species : QStringList{"Thor", "Dante", "RaidouKuzunohaXIV", "Bishamonten",
                                                    "Clotho", "Lachesis", "Atropos"})
                check(appearances.value(species) == 2, "repeated boss appearance is recorded separately");
            const auto &encounters = s.bossEncounters;
            check(appearances.value("Kaiwan") == 3 && encounters.contains(QStringList{"Kaiwan", "Kaiwan", "Kaiwan"}),
                  "the three Kaiwan appear in one documented formation");
            const auto clotho = encounters.indexOf(QStringList{"Clotho"});
            check(clotho >= 0 && encounters.value(clotho + 1) == QStringList{"Lachesis"} &&
                      encounters.value(clotho + 2) == QStringList{"Atropos"} &&
                      encounters.value(clotho + 3) == QStringList{"Clotho", "Lachesis", "Atropos"},
                  "the individual Moirae fights lead to their combined encounter");
        }
        // Use the production spawn-position callback with isolated synthetic species.
        if (!visibility) s.arenaCatalog.load(dir.path());
    }
    s.clock.start();
    s.config.values["wander"]=false;
    s.config.values["effects"]=true;
    s.config.values["desktopArena"]=false;
    s.config.values["allowDesktopActions"]=false;
    const QRect screen=QGuiApplication::primaryScreen()->availableGeometry();
    check(screen.width()>=800 && screen.height()>=600,"real desktop >=800x600 required");
    const QString longWord="SuperExtraordinaryUninterruptedSkillName";
    QJsonObject details{
        {"physical",QJsonObject{{"element","physical"},{"physical",true},{"power",.2},{"cost",0},{"target","enemy"},{"ignoreEvasion",true},{"baseCritical",0}}},
        {"self buff",QJsonObject{{"effect","stage"},{"stage","evasion"},{"delta",1},{"target","self"},{"cost",0}}},
        {"ally buff",QJsonObject{{"effect","stage"},{"stage","attack"},{"delta",1},{"target","ally"},{"cost",0}}},
        {"enemy debuff",QJsonObject{{"effect","stage"},{"stage","defense"},{"delta",-1},{"target","enemy"},{"cost",0}}},
        {"self heal",QJsonObject{{"effect","heal"},{"target","self"},{"heal",.2},{"cost",0}}},
        {"ally heal",QJsonObject{{"effect","heal"},{"target","ally"},{"heal",.2},{"cost",0}}},
        {"enemy heal",QJsonObject{{"effect","heal"},{"target","enemy"},{"heal",.2},{"cost",0}}},
        {"long unlock",QJsonObject{{"name",longWord},{"effect","passive"}}},
        {"short unlock",QJsonObject{{"name","Healing Light"},{"effect","passive"}}}
    };
    QJsonArray skills;
    for(auto it=details.begin();it!=details.end();++it)
        skills.append(QJsonObject{{"name",it.key()},{"unlockLevel",it.key().endsWith("unlock")?2:1}});
    QJsonArray defs;
    const auto definition=[&](QString id,int height,bool model3d,float viewportScale=.75F,int level=1) {
        const QString folder=dir.filePath(id);
        check(QDir().mkpath(folder),"create sprite fixture folder");
        QString path=folder+"/idle.png";
        if(model3d) {
            path=QDir(QStringLiteral(JACKFROST_SOURCE_DIR)).filePath("model.DAE");
            check(QFileInfo::exists(path),"legacy 3D reference model");
        } else {
            QImage sprite(48,height,QImage::Format_ARGB32);
            sprite.fill(Qt::transparent);
            QPainter p(&sprite);
            p.fillRect(QRect(10,0,28,height), visibility && id=="Herobrine" ? QColor(195,70,220) :
                       visibility && id=="TestTall" ? QColor(40,170,220) : QColor(35,160,90));
            p.fillRect(QRect(10,height/3,10,12),QColor(240,30,30));
            p.fillRect(QRect(38,height/3,10,12),QColor(30,30,240));
            p.end();
            check(sprite.save(path),"save sprite reference");
            for(const QString &action:QStringList{"idle","attack","hurt","victory","exorcise"})
                check(sprite.save(folder+"/"+action+"-00.png"),"save action sprite");
        }
        QJsonObject d{{"id",id},{"name",id},{"model",path},{"minLevel",level},
            {"baseStats",QJsonObject{{"hp",500},{"sp",100},{"str",40},{"mag",15},{"vit",10},{"agi",10},{"luk",10}}},
            {"affinities",QJsonObject{}},
            {"animations",QJsonArray{"idle","attack","hurt","victory","exorcise"}},
            {"skills",skills},{"skillDetails",details},{"viewportScale",double(viewportScale)}};
        if(model3d) {d["renderSize"]=.64;d["clipPath"]=QDir(QStringLiteral(JACKFROST_SOURCE_DIR)).filePath("animations/clips.json");}
        defs.append(d);
    };
    definition("TestShort",48,false);
    definition("TestTall",100,false);

    if(test=="level-center" || test=="facing") definition("TestModel",0,true);
    if (boss) {
        if (test == "boss-progression") {
            definition("DemiFiend", 48, false);
            definition("Michael", 48, false, .75F, 90);
            for (const auto &name : QStringList{"Uriel", "Gabriel", "Raphael", "Albion", "Luvah",
                                                "Urizen", "Tharmus", "Urthona"})
                definition(name,48,false);
        }
        definition("Thor",48,false);
        definition("EnderDragon",48,false);
    }
    if (formation) {
        for(int i=3;i<=16;++i)definition(QString("Formation%1").arg(i),48,false,i/4.F);
    }
    QFile f(dir.filePath("fixture.json"));
    check(f.open(QIODevice::WriteOnly),"open test fixture");
    check(f.write(QJsonDocument(QJsonObject{{"maxLevel",99},{"demons",defs}}).toJson())>0,"write test fixture");
    f.close();
    QString error;
    if (!visibility) {
        const bool loaded = s.catalog.load(f.fileName(), &error);
        const QByteArray errorText = error.toUtf8();
        check(loaded, loaded ? "" : errorText.constData());
    }
    else for (const auto &species : QStringList{"Steve","Creeper","Herobrine"})
        check(s.catalog.find(species)!=nullptr,"production character required");
    const auto summon=[&](const QString &species,int x,int y) {
        const QString id=s.manager.summon(species,QPoint(screen.left()+x,screen.top()+y));
        check(!id.isEmpty(),"summon fixture");
        auto &u=s.manager.instances[id];
        u.tactic="manual";u.wander=false;u.manuallyPlaced=true;u.age=3.;
        return id;
    };
    const auto sync=[&] {
        s.syncWindows();
        for(auto *w:s.windows) {
            w->setProperty("previewTimeMs",2400);
            w->setProperty("previewPoseTimeMs",2400);
            w->setProperty("captureBodyBeforeHud",true);
        }
        QApplication::processEvents();
    };
    const auto capture=[&](OverlayWidget *w) {
        check(w && w->rendererReady(),"actual GL renderer ready");
        QImage frame;
        for(int i=0;i<3;++i) { QApplication::processEvents();frame=w->grabFramebuffer(); }
        check(!frame.isNull(),"nonempty framebuffer");
        return frame;
    };
    const auto bounds=[](const QImage &im,const std::function<bool(QColor)> &predicate) {
        QRect result;
        for(int y=0;y<im.height();++y)
            for(int x=0;x<im.width();++x)
                if(predicate(im.pixelColor(x,y)))result|=QRect(x,y,1,1);
        return result;
    };
    const auto colorBounds=[&](const QImage &im,QColor color) {
        return bounds(im,[&](QColor c){return c==color;});
    };
    const auto pump=[&](double dt) {s.advanceInstances(dt);s.advanceBattle();sync();};
    const auto finishAction=[&] {
        for(int i=0;i<200 && s.battle.active() && s.battle.busy();++i)pump(.1);
        check(!s.battle.active() || !s.battle.busy(),"action completed within bounded simulation");
    };
    const auto move=[&](const QString &skill,const QString &target) {
        check(s.battle.awaitingManual(),"manual turn available");
        check(s.battle.manualMoves().value(skill).contains(target),"requested real move legal");
        const auto event=s.battle.step(CombatChoice{skill,target});
        check(event.skill==skill && event.target==target,"requested real move started");
        sync();
        return event;
    };
    if (visibility) {
        const QRect monitor=QGuiApplication::primaryScreen()->geometry();
        const QString probeDir=qEnvironmentVariable("DSP_VISUAL_PROBE_DIR");
        // Use Qt's native OS-level screen capture, not the individual GL
        // framebuffer. The Python runner only analyses screenshots and
        // therefore needs no Pillow, NumPy, Tk or external screenshot utility.
        std::unique_ptr<QWidget> probeBackdrop;
        const auto screenshot=[&](const QString &filename) {
            auto *display=QGuiApplication::primaryScreen();
            check(display!=nullptr,"native screenshot monitor");
            const QImage pixels=display->grabWindow(0).toImage().convertToFormat(QImage::Format_RGB888);
            check(!pixels.isNull(),"native desktop screenshot captured");
            QSaveFile output(QDir(probeDir).filePath(filename));
            check(output.open(QIODevice::WriteOnly),"open native screenshot");
            // Raw P6 RGB is unambiguous and trivial to decode with stdlib.
            const QByteArray header="P6\n"+QByteArray::number(pixels.width())+" "+
                QByteArray::number(pixels.height())+"\n255\n";
            check(output.write(header)==header.size(),"write screenshot header");
            for(int y=0;y<pixels.height();++y) {
                const auto count=qsizetype(pixels.width())*3;
                check(output.write(reinterpret_cast<const char *>(pixels.constScanLine(y)),count)==count,
                      "write screen pixels");
            }
            check(output.commit(),"present screenshot atomically");
        };
        if(!probeDir.isEmpty()) {
            probeBackdrop=std::make_unique<QWidget>(nullptr,Qt::Window|Qt::FramelessWindowHint|
                Qt::WindowDoesNotAcceptFocus);
            probeBackdrop->setAttribute(Qt::WA_ShowWithoutActivating);
            probeBackdrop->setStyleSheet("background-color: #242424");
            probeBackdrop->setGeometry(monitor);
            probeBackdrop->show();
            probeBackdrop->raise();
            QElapsedTimer backdropWait;backdropWait.start();
            while(backdropWait.elapsed()<400) {
                QApplication::processEvents();QThread::msleep(15);
            }
            screenshot("background.ppm");
        }
        const auto rectJson=[](QRect r) {return QJsonArray{r.x(),r.y(),r.width(),r.height()};};
        const auto visible=[&](const QStringList &ids) {
            QElapsedTimer timer;timer.start();
            while(timer.elapsed()<15000) {
                sync();
                s.refreshSharedPresentation();
                bool ready=bool(s.sharedSurface) && s.sharedSurface->isVisible() &&
                    !s.sharedSurface->isMinimized();
                for(const auto &id:ids) {
                    auto *w=s.windows.value(id);
                    ready=ready && w && w->summonFinished() && !w->isMinimized() &&
                          s.sharedSurface->presents(w) && w->sharedFrameVitalsPanel().isValid();
                }
                if(ready)return;
                QThread::msleep(15);
            }
            check(false,"all expected characters have actual completed presented frames");
        };
        const auto checkpoint=[&](const QString &stage,const QStringList &ids,bool item=false) {
            visible(ids);
            QJsonArray expected;
            for(const auto &id:ids) {
                auto *w=s.windows.value(id);
                const QImage &frame=w->sharedCompletedFrame();
                const auto panel=w->sharedFrameVitalsPanel().translated(w->sharedFrameOrigin());
                check(panel.bottom()<=monitor.bottom(),"HP/SP stays within physical screen");
                const QRect region(w->sharedFrameOrigin(),
                    QSize(qRound(frame.width()/frame.devicePixelRatio()),qRound(frame.height()/frame.devicePixelRatio())));
                QJsonArray samples;
                const qreal dpr=frame.devicePixelRatio();
                const QRect localPanel=w->sharedFrameVitalsPanel();
                for(int y=2;y<frame.height()-2;y+=3) {
                    for(int x=2;x<frame.width()-2;x+=3) {
                        const QPoint logical(int(std::floor(x/dpr)),int(std::floor(y/dpr)));
                        if(logical.y()>=localPanel.top()-2) continue;
                        const QColor c=frame.pixelColor(x,y);
                        if(c.alpha()<250) continue;
                        if(frame.pixelColor(x-1,y).alpha()<250 ||
                           frame.pixelColor(x+1,y).alpha()<250 ||
                           frame.pixelColor(x,y-1).alpha()<250 ||
                           frame.pixelColor(x,y+1).alpha()<250) continue;
                        const QPoint global=w->sharedFrameOrigin()+logical;
                        if(!monitor.contains(global)) continue;
                        samples.append(QJsonArray{global.x(),global.y(),c.red(),c.green(),c.blue()});
                    }
                }
                check(samples.size()>=40,"production character has opaque visual reference pixels");
                expected.append(QJsonObject{{"id",id},{"species",s.manager.instances[id].species},
                    {"samples",samples},{"bounds",rectJson(region)},{"hud",rectJson(panel)}});
            }
            if(item) {
                auto &last=*s.fallingItems.front();
                expected.append(QJsonObject{{"id","floor item"},{"color","#e6ad28"},
                    {"bounds",rectJson(last.window->geometry())},{"floor",true}});
            }
            std::cout<<"visibility checkpoint "<<qPrintable(stage)<<"\n"<<std::flush;
            if(probeDir.isEmpty())return;
            QSaveFile manifest(QDir(probeDir).filePath(stage+".json"));
            check(manifest.open(QIODevice::WriteOnly),"open vision checkpoint");
            manifest.write(QJsonDocument(QJsonObject{{"stage",stage},{"monitor",rectJson(monitor)},
                {"expected",expected}}).toJson());
            check(manifest.commit(),"publish vision checkpoint atomically");
            QElapsedTimer timer;timer.start();qint64 nextCapture=0;
            while(!QFileInfo::exists(QDir(probeDir).filePath(stage+".ack")) && timer.elapsed()<30000) {
                QApplication::processEvents();s.refreshSharedPresentation();
                if(timer.elapsed()>=nextCapture) {
                    screenshot(stage+".ppm");
                    nextCapture=timer.elapsed()+250;
                }
                QThread::msleep(15);
            }
            check(QFileInfo::exists(QDir(probeDir).filePath(stage+".ack")),"native screenshot verified");
        };
        s.config.values["herobrineSightings"]=5;
        s.config.values["bossUnlocks"]=QJsonArray{};
        s.config.values["bossStreaks"]=QJsonObject{};
        const auto player=summon("Steve",screen.width()/4,screen.height()/3);
        QStringList party{player};
        checkpoint("00-before",party);
        const int requested=qEnvironmentVariableIntValue("DSP_VISIBILITY_ROUNDS");
        const int rounds=requested>0?qBound(1,requested,10):2;
        for(int round=0;round<rounds;++round) {
            const QString prefix=QString("%1-").arg(round+1,2,10,QChar('0'));
            check(s.beginHerobrineIntro(party,true,false,&error), error);
            s.herobrineIntroMinimize=true; // real reveal path, without touching foreign applications
            const auto protectedWindows=s.herobrineProtectedWindows();
            check(protectedWindows.contains(quintptr(s.sharedSurface->winId())),"real compositor protected");
            for(const auto &id:party)
                check(protectedWindows.contains(quintptr(s.windows[id]->winId())),"render producer protected");
            s.sharedSurface->showMinimized();s.windows[player]->showMinimized();
            QApplication::processEvents();
            s.advanceHerobrineIntro();
            checkpoint(prefix+"intro-recovered",party);
            QElapsedTimer reveal;reveal.start();
            while(!s.herobrineIntroParty.isEmpty() && reveal.elapsed()<10000) {
                s.advanceHerobrineIntro();QApplication::processEvents();QThread::msleep(15);
            }
            check(s.battle.active() && !s.encounterBossId.isEmpty(),"real Herobrine battle revealed");
            const auto bossId=s.encounterBossId;
            check(s.desktopArena && s.desktopArena->isVisible(),"real boss arena attached");
            QStringList fighters=party;fighters<<bossId;
            checkpoint(prefix+"battle-visible",fighters);
            s.sharedSurface->showMinimized();s.windows[bossId]->showMinimized();
            QApplication::processEvents();
            checkpoint(prefix+"battle-recovered",fighters);
            check(s.execute({"battle","stop"}).ok,"stop real boss battle");
            for(int i=0;i<40;++i)pump(.1);
            check(!s.battle.active() && !s.manager.instances.contains(bossId),"temporary boss removed");
            QElapsedTimer fade;fade.start();
            while(s.desktopArena && s.desktopArena->isVisible() && fade.elapsed()<3000) {
                QApplication::processEvents();s.refreshSharedPresentation();QThread::msleep(15);
            }
            check(!s.desktopArena || !s.desktopArena->isVisible(),"boss arena fully faded out");
            checkpoint(prefix+"after-battle",party);
            if(round==0) {
                party<<summon("Creeper",screen.width()/2,screen.height()/3);
                checkpoint(prefix+"new-summon",party);
            }
        }
        // Explicit hide must not be undone by the recovery watchdog.
        s.setDemonsHidden(true);
        check(!s.sharedSurface->isVisible(),"intentional hide honored");
        s.setDemonsHidden(false);
        checkpoint("90-unhidden",party);
        // Force the logical origin past the screen. The actual presented
        // SP box must be clamped to the last physical pixel, not the dock.
        auto &unit=s.manager.instances[player];
        unit.position.setY(monitor.bottom()+100);
        visible(party);
        auto *w=s.windows.value(player);
        std::cerr
            << "FLOOR DEBUG"
            << " monitorBottom=" << monitor.bottom()
            << " unitY=" << unit.position.y()
            << " rawOriginY=" << w->sharedRawFrameOrigin().y()
            << " cappedOriginY=" << w->sharedFrameOrigin().y()
            << " panelBottom=" << w->sharedFrameVitalsPanel().bottom()
            << " finalBottom=" << w->sharedFrameVitalsPanel().translated(w->sharedFrameOrigin()).bottom()
            << std::endl;
        check(w->sharedFrameVitalsPanel().translated(w->sharedFrameOrigin()).bottom()==monitor.bottom(),
              "SP panel can reach, but never cross, the final monitor pixel");
        checkpoint("91-floor-hud",party);
        check(QDir().mkpath(dir.filePath("items/assets")),"floor item fixture directory");
        QImage itemImage(32,32,QImage::Format_ARGB32);itemImage.fill(QColor("#e6ad28"));
        check(itemImage.save(dir.filePath("items/assets/ground.png")),"floor item fixture image");
        QFile itemDef(dir.filePath("items/ground.json"));
        check(itemDef.open(QIODevice::WriteOnly),"floor item fixture definition");
        itemDef.write(R"({"id":"ground-test","visual":{"type":"image","path":"assets/ground.png","sizePx":80},"effect":{"trigger":"contact","resource":"hp","percent":10}})");
        itemDef.close();
        check(s.itemCatalog.load(dir.path()).isEmpty(),"floor item fixture loaded");
        check(s.dropItem("ground-test",monitor.right()-100),"drop real item");
        for(int i=0;i<100 && !s.fallingItems.empty() && s.fallingItems.front()->fall.landedAge==0.;++i) {
            s.tickItems(.1);QApplication::processEvents();
        }
        check(s.fallingItems.size()==1,"item still on desktop");
        auto &item=*s.fallingItems.front();
        const bool itemAtGround=item.fall.landedAge>0. && item.window->geometry().bottom()==monitor.bottom();
        if (!itemAtGround) {
            std::cerr << "ITEM FLOOR DEBUG"
                      << " landedAge=" << item.fall.landedAge
                      << " position=" << item.fall.position.x() << ',' << item.fall.position.y()
                      << " size=" << item.fall.size
                      << " windowGeometry=" << item.window->geometry().x() << ','
                      << item.window->geometry().y() << ',' << item.window->geometry().width() << ','
                      << item.window->geometry().height()
                      << " itemAreaBottom=" << item.area.bottom()
                      << " monitorBottom=" << monitor.bottom()
                      << std::endl;
        }
        check(itemAtGround,
              "item lands at same final pixel as the SP panel");
        checkpoint("92-floor-item",party,true);
        return 0;
    }
    if (formation) {
        const QRect available=screen.adjusted(0,36,0,-16);
        const int half=std::min(available.width()/2,(available.width()+1)/2);
        const auto small=OverlayWidget::spawnBounds(.75F);
        check(small.width()<=half && small.height()<=available.height(),"desktop can fit one member per team");
        QString species="TestShort";
        int n=std::min(4,half/small.width());
        bool row=test=="formation-line";
        if (!row) {
            // Choose a footprint for which the row does not fit but a grid
            // provably does. No arbitrary resolution-specific fixture.
            n=0;
            for(int k=16;k>=3 && !n;--k) {
                const QRect box=OverlayWidget::spawnBounds(k/4.F);
                for(int count=4;count>=2;--count) {
                    if(box.width()*count>half && box.width()<=half &&
                       (half/box.width())*(available.height()/box.height())>=count) {
                        n=count;species=QString("Formation%1").arg(k);break;
                    }
                }
            }
            check(n>=2,"screen supports a crowded but nonoverlapping formation fixture");
        }
        // Bypass placement ONLY to seed an intentionally stacked initial
        // arrangement; startBattle must invoke the real production planner.
        const auto placement=s.manager.findSpawnPosition;
        s.manager.findSpawnPosition={};
        QStringList a,b;
        for(int i=0;i<n;++i) {
            a<<summon(species,screen.width()/2,screen.height()/2);
            b<<summon(species,screen.width()/2,screen.height()/2);
        }
        s.manager.findSpawnPosition=placement;
        check(s.startBattle(a,b,&error), error);
        check(s.battle.active(),"real battle started");
        const auto box=OverlayWidget::spawnBounds(s.catalog.find(species)->viewportScale);
        QList<QRect> occupied;
        int baseline=0;
        for(const auto &id:a+b) {
            const QRect footprint=box.translated(s.manager.instances[id].position);
            check(screen.contains(footprint),"combatant footprint remains on screen");
            for(const auto &other:occupied)
                check(!footprint.intersects(other),"no overlap when a nonoverlapping arrangement exists");
            if(row) {
                if(occupied.isEmpty())baseline=footprint.bottom();
                check(footprint.bottom()==baseline,"all fighters share one horizontal line when it fits");
            }
            occupied.append(footprint);
        }
        sync();
        for(const auto &id:a+b) {
            auto *w=s.windows.value(id);
            capture(w);
            check(!w->bodyBeforeHudForTest().isNull(),"real body frame available");
        }
        QList<QRect> bodies;
        for(const auto &id:a+b) {
            auto *w=s.windows.value(id);
            const QRect body=bounds(w->bodyBeforeHudForTest(),[](QColor c){return c.alpha()>48;});
            check(!body.isEmpty(),"actual body visible");
            const qreal dpr=w->devicePixelRatioF();
            const QRect logical=QRectF(body.x()/dpr,body.y()/dpr,body.width()/dpr,body.height()/dpr).toAlignedRect();
            const QRect global=logical.translated(w->mapToGlobal(QPoint()));
            for(const auto &other:bodies)check(!global.intersects(other),"rendered character bodies do not overlap");
            bodies.append(global);
        }
        return 0;
    }
    if (boss) {
        const QString hero=summon(test == "boss-progression" ? "DemiFiend" : "TestShort",100,150);
        s.config.values["bossUnlocks"]=QJsonArray{};
        if (test == "boss-progression") {
            const QString other = summon("TestTall",450,150);
            check(s.captureCampaignCheckpoint("TestCheckpoint", &error), error);
            s.config.values["bossStreaks"]=QJsonObject{{hero,9}};
            check(s.startBattle({hero},{other},&error), error);
            check(s.encounterBossId.isEmpty(),"nine consecutive wins do not qualify");
            s.battle.cancel();
            s.config.values["bossStreaks"]=QJsonObject{{hero,10}};
            check(s.nextBossTeam()==QStringList{"Thor"},"first Thor appearance");
            s.recordBossWin("Thor");
            check(!s.availableSpecies().contains("Thor"),"first win keeps Thor locked");
            const QStringList zoa{"Albion","Luvah","Urizen","Tharmus","Urthona"};
            check(s.nextBossTeam()==zoa,"all five required together");
            check(s.startBattle({hero},{other},&error), error);
            check(s.encounterSecond.size()==5,"five bosses deployed");
            check(s.save(&error), error);
            QFile savedConfig(dir.filePath("config.json"));
            check(savedConfig.open(QIODevice::ReadOnly), "read saved campaign checkpoint");
            const auto savedRoster = QJsonDocument::fromJson(savedConfig.readAll()).object()["instances"].toArray();
            check(savedRoster.size()==2,"temporary bosses excluded from save");
            for (const auto &entry : savedRoster)
                check(!s.encounterSecond.contains(entry.toObject()["id"].toString()), "no temporary boss ID in persisted roster");
            s.battle.cancel();
            for (const auto &id : s.encounterSecond) s.manager.instances.remove(id);
            for (const auto &name : zoa) s.recordBossWin(name);
            check(s.startBattle({hero},{other},&error), error);
            const QStringList trio{"Uriel","Gabriel","Raphael"};
            check(!s.availableSpecies().contains("Michael"),
                  "level-90 Michael stays locked until campaign progression reaches his level");
            check(s.bossSpecies.count("Uriel")==1,"Uriel has no separate boss encounter");
            check(s.encounterBossTeam==trio && s.encounterSecond.size()==3,"one combined archangel battle");
            for (const auto &id : s.encounterSecond)
                check(s.battle.displayTeam(id)==2,"each archangel fights on the opposing team");
            s.manager.instances[s.encounterSecond.first()].stats.hp=0;
            s.advanceBattle();
            check(s.battle.active(),"one defeat does not end the trio encounter");
            for (const auto &name : trio)
                check(!s.availableSpecies().contains(name),"no partial unlock");
            for (const auto &id : s.encounterSecond) s.manager.instances[id].stats.hp=0;
            s.advanceBattle();
            for (const auto &name : trio)
                check(s.availableSpecies().contains(name),"team victory unlocks all three");
            check(s.config.values["bossStreaks"].toObject().isEmpty(),"boss resets streak");
            check(s.nextBossTeam()==QStringList{"Thor"},"second Thor appearance");
            s.recordBossWin("Thor");
            check(s.availableSpecies().contains("Thor"),"both wins unlock Thor");
            check(s.nextBossTeam()==QStringList{"EnderDragon"},"original bosses retained");
            return 0;
        }
        s.config.values["bossStreaks"]=QJsonObject{{hero,20}};
        if(test=="boss-manual") {
            const QString ordinary=summon("TestTall",450,150);
            const auto before=s.manager.instances.keys();
            // Qualified fighter deliberately supplied in the second team.
            check(s.startBattle({ordinary},{hero},&error), error);
            check(s.encounterFirst==QStringList{hero},"qualified party takes priority");
            check(s.encounterBossSpecies=="Thor" && s.encounterSecond.size()==1,"next battle is the first locked boss");
            check(s.encounterSecond.first()==s.encounterBossId,"boss is the only enemy");
            check(s.manager.instances.size()==before.size()+1,"only boss summoned by manual encounter");
            for(const auto &id:s.manager.instances.keys())
                if(!before.contains(id))check(id==s.encounterBossId,"no unrelated new summon");
            check(s.battle.displayTeam(ordinary)==0,"ordinary opponent excluded from boss battle");
        } else {
            if(test=="boss-next-locked")s.config.values["bossUnlocks"]=QJsonArray{"Thor"};
            const QString expected=test=="boss-next-locked"?"EnderDragon":"Thor";
            const auto before=s.manager.instances.keys();
            // Exercise the real random scheduler at successive due times.
            // A missed random draw is fine; no ordinary battle may precede the boss.
            for(int attempt=0;attempt<100 && !s.battle.active();++attempt)
                s.randomEncounter(s.randomSchedule.nextAt());
            check(s.battle.active(),"eligible encounter eventually starts");
            check(s.encounterBossSpecies==expected,"first eligible battle is the next locked boss");
            check(s.encounterFirst==QStringList{hero},"only the existing qualified party participates");
            check(s.encounterSecond==QStringList{s.encounterBossId},"only the selected boss is opposing");
            check(s.manager.instances.size()==before.size()+1,"random boss encounter summons no extra demons");
            for(const auto &id:s.manager.instances.keys())
                if(!before.contains(id))check(id==s.encounterBossId,"new instance belongs to boss encounter");
        }
        return 0;
    }
    if(test=="facing") {
        const QString farEnemy=summon("TestShort",20,150);
        const QString ally=summon("TestModel",145,150);
        const QString actor=summon("TestShort",330,150);
        const QString nearEnemy=summon("TestShort",550,150);
        const QStringList a{actor,ally},b{farEnemy,nearEnemy};
        s.manager.instances[actor].stats.speed=90;
        s.manager.instances[ally].stats.speed=20;
        for(const auto &id:b)s.manager.instances[id].stats.speed=5;
        for(const auto &id:a+b)s.manager.instances[id].stats.hp=250;
        check(s.battle.start(a,b),"real facing battle");
        sync();
        int failures=0,samples=0;
        QMap<QString,bool> expectedDirection;
        const auto logicalCenter=[&](const QString &id) {
            const auto &unit=s.manager.instances[id];
            return unit.position+OverlayWidget::spawnBounds(s.catalog.find(unit.species)->viewportScale).center();
        };
        // The oracle is sampled only when a battle starts or the user moves
        // a combatant. It is not derived from the frame, action, or target.
        const auto snapshotDirections=[&] {
            for(const auto &id:a+b) {
                if(!s.manager.instances.contains(id))continue;
                const auto center=logicalCenter(id);
                QString nearest;double distance=1e30;
                for(const auto &foe:(a.contains(id)?b:a)) {
                    if(!s.manager.instances.contains(foe) || s.manager.instances[foe].stats.hp<=0 ||
                       s.manager.instances[foe].removing)continue;
                    const auto delta=logicalCenter(foe)-center;
                    const double d=double(delta.x())*delta.x()+double(delta.y())*delta.y();
                    if(d<distance){distance=d;nearest=foe;}
                }
                if(!nearest.isEmpty() && logicalCenter(nearest).x()!=center.x())
                    expectedDirection[id]=logicalCenter(nearest).x()>center.x();
            }
        };
        snapshotDirections();
        const auto verify=[&](const QString &label, bool comparePixels=false) {
            for(const auto &id:a+b) {
                if(!s.manager.instances.contains(id) || !expectedDirection.contains(id))continue;
                auto *w=s.windows.value(id);
                // One real render per sample; the shared capture helper
                // performs three grabs, which is unnecessary here after startup.
                check(w && w->rendererReady(),"facing renderer ready");
                check(!w->grabFramebuffer().isNull(),"facing framebuffer rendered");
                const bool expected=expectedDirection.value(id);
                bool actual=false;
                if(s.manager.instances[id].species=="TestModel") {
                    // Compare the real 3D body to independently forced left/right
                    // renderings at the same frozen pose. Do not use the combat
                    // target or a getter that could share the implementation bug.
                    const QImage observed=w->bodyBeforeHudForTest();
                    // The actual model yaw must stay at +/-45 even when a
                    // clip requests a frontal pose, including victory.
                    const float yaw=w->renderedFacingYawForTest();
                    if(std::abs(yaw-(expected?45.F:-45.F))>.01F) {
                        ++failures;
                        std::cerr<<"Rendered yaw changed "<<qPrintable(label)<<" yaw="<<yaw<<"\n";
                    }
                    actual=yaw>0.F;
                    if(comparePixels) {
                    w->setBattleFacing(true,true);check(!w->grabFramebuffer().isNull(),"right reference rendered");
                    const QImage right=w->bodyBeforeHudForTest();
                    w->setBattleFacing(false,true);check(!w->grabFramebuffer().isNull(),"left reference rendered");
                    const QImage left=w->bodyBeforeHudForTest();
                    const auto difference=[](const QImage &x,const QImage &y) {
                        if(x.isNull()||x.size()!=y.size())return 1e30;
                        double sum=0.;int count=0;
                        for(int j=0;j<x.height();++j)for(int i=0;i<x.width();++i) {
                            const auto a=x.pixelColor(i,j),b=y.pixelColor(i,j);
                            if(a.alpha()<=48&&b.alpha()<=48)continue;
                            ++count;
                            sum+=std::abs(a.red()-b.red())+std::abs(a.green()-b.green())+
                                 std::abs(a.blue()-b.blue())+std::abs(a.alpha()-b.alpha());
                        }
                        return count?sum/count:1e30;
                    };
                    const double lr=difference(left,right);
                    const double dr=difference(observed,right),dl=difference(observed,left);
                    if(lr<1. || std::min(dr,dl)>=lr*.5) {
                        ++failures;
                        std::cerr<<"3D facing indistinguishable or inconsistent "<<qPrintable(label)
                                 <<" left-right="<<lr<<" observed-right="<<dr<<" observed-left="<<dl<<"\n";
                    }
                    actual=dr<dl;
                    s.syncWindows(); // restore the production presentation state
                    }
                } else {
                    // Alpha-only asymmetric silhouette survives hurt/status tint.
                    const auto sprite=w->currentSprite;
                    check(sprite.width()==48,"actual directional sprite captured");
                    int left=0,right=0;
                    for(int y=0;y<sprite.height();++y)for(int x=0;x<10;++x) {
                        left+=sprite.pixelColor(x,y).alpha()>100;
                        right+=sprite.pixelColor(sprite.width()-1-x,y).alpha()>100;
                    }
                    check((left>0)!=(right>0),"asymmetric direction marker present");
                    actual=right>left;
                }
                ++samples;
                if(actual!=expected) {
                    ++failures;
                    std::cerr<<"Facing mismatch "<<qPrintable(label)<<" actor="<<qPrintable(id)
                        <<" expectedRight="<<expected<<" actualRight="<<actual<<"\n";
                }
            }
        };
        verify("initial",true);
        const QList<QPair<QString,QString>> cases{
            {"self buff",actor},{"ally buff",ally},{"enemy debuff",farEnemy},
            {"self heal",actor},{"ally heal",ally},{"enemy heal",farEnemy},{"physical",farEnemy},{"pass",actor}};
        for(const auto &c:cases) {
            // Pass other turns rather than modifying the controller's actor.
            for(int n=0;n<12 && s.battle.currentActor()!=actor;++n) {
                const QString other=s.battle.currentActor();
                move("pass",other);finishAction();
            }
            check(s.battle.currentActor()==actor,"actor gets next legal turn");
            for(const auto &id:a+b)s.manager.instances[id].stats.hp=250;
            std::cout<<"Facing phase: "<<qPrintable(c.first)<<std::endl;
            move(c.first,c.second);
            verify(c.first+" start",true);
            for(int n=0;n<200 && s.battle.active() && s.battle.busy();++n) {
                pump(.1);verify(c.first+" animation/effect");
            }
            check(s.battle.active()&&!s.battle.busy(),"battle stays active after event");
            verify(c.first+" settled");
            if(c.first=="self buff")check(s.battle.combatModifiers(actor)[1]>0,"self evasion buff actually applied");
            if(c.first=="ally buff")check(s.battle.combatModifiers(ally)[0]>0,"ally attack buff actually applied");
            if(c.first=="enemy debuff")check(s.battle.combatModifiers(farEnemy)[2]<0,"enemy defense debuff actually applied");
            if(c.first.endsWith("heal"))check(s.manager.instances[c.second].stats.hp>250,"recipient actually healed");
            if(c.first=="physical")check(s.manager.instances[farEnemy].stats.hp<250,"enemy actually took damage");
        }
        // Exercise the same movement callback used by the real drag handler.
        // Move a previously right-facing actor beyond both opponents.
        check(expectedDirection.value(actor),"actor initially faces right");
        auto *dragged=s.windows.value(actor);
        check(bool(dragged->onMoved),"real drag callback installed");
        dragged->onMoved(QPoint(screen.left()+720,screen.top()+150)-dragged->canvasOriginOffset());
        snapshotDirections();
        check(!expectedDirection.value(actor),"drag crosses opponents and reverses expected facing");
        sync();
        verify("after drag",true);

        // Kill both opponents through legal combat actions, not by calling
        // finish() or forcing the victory pose. The last direction must survive
        // removal of the closest opponent, victory, and post-battle reports.
        std::cout<<"Facing phase: defeat and victory"<<std::endl;
        for(const auto &foe:b) {
            for(int n=0;n<12 && s.battle.active() && s.battle.currentActor()!=actor;++n) {
                move("pass",s.battle.currentActor());finishAction();
            }
            check(s.battle.active() && s.battle.currentActor()==actor,"legal finishing turn");
            s.manager.instances[actor].stats.attack=999;
            s.manager.instances[foe].stats.hp=1;
            move("physical",foe);
            verify("finishing attack");
            for(int n=0;n<200 && s.battle.active() && s.battle.busy();++n) {
                pump(.1);verify("defeat transition");
            }
            check(!s.battle.active() || !s.battle.busy(),"finishing action completed");
        }
        check(!s.battle.active() && s.battle.result()=="Time A venceu","real victory reached");
        check(s.battle.postBattlePending().contains(actor) && s.battle.postBattlePending().contains(ally),
              "both sprite and model are presenting victory");
        bool sawVictory=false;
        for(int n=0;n<100;++n) {
            sawVictory=sawVictory || s.manager.instances[actor].animation.state()=="victory";
            verify("victory and final presentation",n==0 || n==5 || n==12);
            if(s.battle.victoryFinished(actor) && s.battle.victoryFinished(ally))break;
            pump(.1);
        }
        check(sawVictory,"actual victory animation sampled");
        check(s.battle.victoryFinished(actor) && s.battle.victoryFinished(ally),"victory completed");
        const qint64 presentationStart=s.simulationTime();
        s.updateBattlePresentation(presentationStart);
        s.updateBattlePresentation(presentationStart+7500);
        sync();verify("results after victory",true);
        std::cout<<"Facing samples="<<samples<<" mismatches="<<failures<<"\n";
        check(failures==0,"facing stays locked throughout battle and victory except on drag");
        return 0;
    }
    const QString first=summon("TestShort",100,200);
    const QString second=summon(test=="level-center"?"TestModel":"TestTall",360,200);
    const QString enemy=summon("TestShort",550,200);
    QStringList winners{first,second};
    if(test=="level-center")winners.append(summon("TestTall",100,340));
    // These presentation regressions require a real reward to cross the new
    // default-level demon XP curve. Seed only partial XP; the battle still
    // must grant the level and unlocks through its normal result path.
    for(const auto &id:winners) {
        auto &unit=s.manager.instances[id];
        const auto *definition=s.catalog.find(unit.species);
        const int threshold=unit.experienceForNextLevel(*definition);
        unit.experience=std::max(0,threshold-100);
    }
    s.manager.instances[first].stats.speed=90;
    s.manager.instances[first].stats.attack=999;
    s.manager.instances[second].stats.speed=20;
    s.manager.instances[enemy].stats.speed=1;
    s.manager.instances[enemy].stats.hp=1;
    if(test.startsWith("arena-fade")) {
        // A tiny synthetic backdrop exercises the real desktop layer and
        // battle lifecycle without relying on the user's arena artwork.
        QDir root(dir.path());
        check(root.mkpath("catalog/arenas"),"create external arena catalog");
        QImage backdrop(32,32,QImage::Format_RGB32);backdrop.fill(QColor(40,80,160));
        check(backdrop.save(root.filePath("backdrop.png")),"save backdrop");
        QFile definition(root.filePath("catalog/arenas/fade.json"));
        check(definition.open(QIODevice::WriteOnly),"open fade fixture");
        check(definition.write(QJsonDocument(QJsonObject{{"version",1},{"id","fade"},{"name","Fade"},
            {"boss",QJsonValue(QJsonValue::Null)},{"image","backdrop.png"}}).toJson())>0,"write fade fixture");
        definition.close();
        s.arenaCatalog.load(root.filePath("catalog"));
        check(s.arenaCatalog.find("fade")!=nullptr,"external arena loaded");
        s.config.values["desktopArena"]=true;
        // This fixture does not test placement; it is covered separately.
        s.manager.findSpawnPosition=[](const DemonSpecies &,QPoint p)->std::optional<QPoint>{return p;};
        // This regression isolates arena presentation using a synthetic party;
        // protagonist enforcement is covered by campaign-protagonist.
        qputenv("DSP_BENCHMARK_CONTROLLED", "1");
        check(s.startBattle(winners,{enemy},&error), error);
        check(s.desktopArena && s.desktopArena->isVisible(),"arena actually attached at battle start");
    } else {
        check(s.battle.start(winners,{enemy}),"real progression battle");
    }
    const auto arenaOpacity=[&]()->double {
#ifdef Q_OS_WIN
        BYTE alpha=0;DWORD flags=0;
        check(GetLayeredWindowAttributes(reinterpret_cast<HWND>(s.desktopArena->winId()),nullptr,&alpha,&flags)!=0 &&
              (flags & LWA_ALPHA),"native desktop alpha readable");
        return double(alpha)/255.;
#else
        return s.desktopArena->windowOpacity();
#endif
    };
    const auto sampleFade=[&](bool rising) {
        QElapsedTimer timer;timer.start();
        double previous=arenaOpacity();
        bool intermediate=previous>.02 && previous<.98;
        while(timer.elapsed()<850) {
            QApplication::processEvents();
            const double current=arenaOpacity();
            check(rising?current+0.01>=previous:current-0.01<=previous,"fade opacity monotonic");
            intermediate=intermediate || (current>.02 && current<.98);
            previous=current;
            if(rising?current>=.99:!s.desktopArena->isVisible())break;
            QThread::msleep(8);
        }
        check(intermediate,"fade contains a genuinely intermediate alpha");
        check(rising?previous>=.99:(previous<=.01 && !s.desktopArena->isVisible()),"fade reaches correct endpoint");
    };
    if(test.startsWith("arena-fade")) {
        check(arenaOpacity()<=.01,"battle wallpaper starts transparent");
        sampleFade(true);
        if(test=="arena-fade-stop") {
            check(s.execute({"battle","stop"}).ok,"real battle stop");
            check(s.desktopArena && s.desktopArena->isVisible() && arenaOpacity()>=.98,"stop begins fade before hiding wallpaper");
            sampleFade(false);
            return 0;
        }
    }
    sync();
    for(int i=0;i<20 && s.battle.active();++i) {
        const auto actor=s.battle.currentActor();
        if(winners.contains(actor))move("physical",enemy);
        else move("pass",actor);
        finishAction();
    }
    check(!s.battle.active(),"battle really ended");
    for(int i=0;i<100;++i) {
        bool ready=true;
        for(const auto &id:winners)ready=ready&&s.battle.victoryFinished(id);
        if(ready)break;
        pump(.1);
    }
    for(const auto &id:winners) {
        check(s.battle.victoryFinished(id),"victory animation finished");
        check(s.manager.instances[id].stats.level==2,"genuine level gain");
        check(s.battle.levelUpPending().contains(id),"level-up queued by real battle");
        check(s.battle.learnedSkills.value(id).contains(longWord) &&
              s.battle.learnedSkills.value(id).contains("Healing Light"),"genuine new skill rewards");
    }
    const qint64 start=s.simulationTime();
    s.updateBattlePresentation(start);
    s.updateBattlePresentation(start+500);
    if(test=="level-center") {
        int failures=0;
        for(const auto &id:winners) {
            auto *w=s.windows.value(id);
            const auto frame=capture(w),bodyFrame=w->bodyBeforeHudForTest();
            check(!bodyFrame.isNull()&&bodyFrame.size()==frame.size(),"same-frame pre-HUD capture");
            const auto body=bounds(bodyFrame,[](QColor c){return c.alpha()>48;});
            const auto gold=colorBounds(frame,QColor("#FFD700"));
            check(!body.isEmpty()&&!gold.isEmpty(),"level-up and actual body both visible");
            const auto anatomy=w->anatomicalBoundsForTest();
            check(anatomy.isValid(),"valid anatomy for level-up");
            const QPointF expected=anatomy.center()*w->devicePixelRatioF();
            const QPointF actual(gold.x()+gold.width()/2.,gold.y()+gold.height()/2.);
            const double tolerance=2.*w->devicePixelRatioF();
            std::cout<<qPrintable(id)<<" body="<<body.x()<<","<<body.y()<<","<<body.width()<<","<<body.height()
                <<" expected="<<expected.x()<<","<<expected.y()<<" actual="<<actual.x()<<","<<actual.y()<<"\n";
            if(std::abs(actual.y()-expected.y())>tolerance || std::abs(actual.x()-expected.x())>tolerance)++failures;
            // The synthetic sprites have no wings or equipment and their
            // actual midpoint must remain close to the painted body midpoint.
            if(s.manager.instances[id].species!="TestModel") {
                const QPointF bodyMid(body.x()+body.width()/2.,body.y()+body.height()/2.);
                if(std::abs(actual.y()-bodyMid.y())>tolerance || std::abs(actual.x()-bodyMid.x())>tolerance)++failures;
            }
        }
        check(failures==0,"LEVEL UP at actual character midpoint, not viewport center");
        return 0;
    }
    if(test=="report-timeout-sync" || test=="report-click-sync" || test=="arena-fade") {
        // Force a real presentation-start offset, like winners with different
        // victory animation durations; do not forge or bypass battle rewards.
        if(test!="arena-fade") {
            s.levelEffectStarts[second]=start+700;
            s.updateBattlePresentation(start+6801);
            check(!s.windows.value(first)->battleReport.isEmpty(),"first result begins");
            check(s.windows.value(second)->battleReport.isEmpty(),"second winner still showing unlock notice");
            s.updateBattlePresentation(start+7501);
        } else {
            // Same report start isolates the fade test from report synchronization.
            s.updateBattlePresentation(start+6801);
        }
        for(const auto &id:winners)
            check(!s.windows.value(id)->battleReport.isEmpty(),"all result panels now displayed");
        if(test=="report-click-sync") {
            auto *w=s.windows.value(second);
            capture(w);
            const QPoint point=w->logicalVisualBounds().center()+w->canvasOriginOffset();
            const QPoint global=w->mapToGlobal(point);
            check(w->rect().contains(point),"click on result owner");
            QMouseEvent press(QEvent::MouseButtonPress,QPointF(point),QPointF(global),Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
            QMouseEvent release(QEvent::MouseButtonRelease,QPointF(point),QPointF(global),Qt::LeftButton,Qt::NoButton,Qt::NoModifier);
            QApplication::sendEvent(w,&press);
            QApplication::sendEvent(w,&release);
        } else {
            check(s.reportUntil.contains(first) && s.reportUntil.contains(second),"both reports have deadlines");
            const qint64 deadline=std::min(s.reportUntil.value(first),s.reportUntil.value(second));
            s.updateBattlePresentation(deadline-1);
            for(const auto &id:winners)check(!s.windows.value(id)->battleReport.isEmpty(),"no early dismissal");
            if(test=="arena-fade")
                check(s.desktopArena->isVisible() && arenaOpacity()>=.99,"wallpaper remains opaque until reports finish");
            s.updateBattlePresentation(deadline);
        }
        for(const auto &id:winners) {
            check(s.windows.value(id)->battleReport.isEmpty(),"all reports disappear in same transition");
            check(s.windows.value(id)->activeUnlockNotice().isEmpty(),"no leftover unlock notice");
            check(!s.battle.postBattlePending().contains(id),"all winners released together");
            check(!s.reportUntil.contains(id),"no leftover report deadline");
        }
        if(test=="arena-fade") {
            check(s.desktopArena && s.desktopArena->isVisible() && arenaOpacity()>=.98,"fade-out starts before wallpaper disappears");
            sampleFade(false);
        }
        return 0;
    }
    s.updateBattlePresentation(start+1801);
    const auto noticeCheck=[&](const QString &id) {
        auto *w=s.windows.value(id);
        const QString notice=w->activeUnlockNotice();
        check(notice.contains(longWord)&&notice.contains("Healing Light"),"actual reward activates full unlock message");
        const QImage frame=capture(w);
        const QRect panel=colorBounds(frame,QColor(18,15,26));
        const QRect gold=bounds(frame,[](QColor c){return c.alpha()>200&&c.red()>180&&c.green()>145&&c.blue()<155;}).intersected(panel);
        check(!panel.isEmpty()&&!gold.isEmpty(),"actual unlock notice visible in framebuffer");
        check(panel.adjusted(2,2,-2,-2).contains(gold),"notice glyphs not clipped");
        check(w->battleReport.isEmpty(),"notice precedes result");
        return frame.copy(panel);
    };
    if(test=="unlock-visible") {
        for(const auto &id:winners)noticeCheck(id);
        return 0;
    }
    if(test=="unlock-layout") {
        int failures=0;
        for(const auto &id:winners) {
            const auto actual=noticeCheck(id);
            auto *w=s.windows.value(id);
            const qreal dpr=w->devicePixelRatioF();
            const QString notice=w->activeUnlockNotice();
            // Reconstruct independent word-only layout using the measured
            // panel, not the production TextWrapAnywhere flag. Compare the
            // actual raster's glyph mask with each permissible font size.
            const auto ink=[](QColor c){return c.red()>180&&c.green()>145&&c.blue()<155;};
            double best=1.;
            for(int px=6;px<=16;++px) {
                QFont font=QApplication::font();font.setBold(true);
                font.setStyleStrategy(QFont::PreferAntialias);font.setPixelSize(px);
                const QRect area(8,8,qRound(actual.width()/dpr)-16,qRound(actual.height()/dpr)-16);
                QFontMetrics metrics(font);
                bool fits=true;
                for(const auto &word:notice.split(' ',Qt::SkipEmptyParts))
                    if(metrics.horizontalAdvance(word)>area.width())fits=false;
                constexpr int flags=Qt::AlignCenter|Qt::TextWordWrap;
                if(!fits || metrics.boundingRect(area,flags,notice).height()>area.height())continue;
                QImage reference(actual.size(),QImage::Format_RGB32);
                reference.setDevicePixelRatio(dpr);reference.fill(QColor(18,15,26));
                QPainter p(&reference);p.setFont(font);p.setPen(QColor("#ffdf71"));
                p.setRenderHint(QPainter::TextAntialiasing,true);p.drawText(area,flags,notice);p.end();
                for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx) {
                    int mismatch=0,united=0;
                    for(int y=0;y<actual.height();++y)for(int x=0;x<actual.width();++x) {
                        const bool a=ink(actual.pixelColor(x,y));
                        const bool b=reference.rect().contains(x+dx,y+dy)&&ink(reference.pixelColor(x+dx,y+dy));
                        mismatch+=a!=b;united+=a||b;
                    }
                    if(united)best=std::min(best,double(mismatch)/united);
                }
            }
            std::cout<<qPrintable(id)<<" centered whole-word raster mismatch="<<best<<"\n";
            if(best>.12)++failures;
        }
        check(failures==0,"all words unbroken, complete and centered in actual notice");
        return 0;
    }
    check(test=="unlock-skip","known regression mode");
    for(const auto &id:winners)noticeCheck(id);
    auto *clicked=s.windows.value(first);
    const QPoint point=clicked->logicalVisualBounds().center()+clicked->canvasOriginOffset();
    const QPoint global=clicked->mapToGlobal(point);
    check(clicked->rect().contains(point),"click on actual character body");
    QMouseEvent press(QEvent::MouseButtonPress,QPointF(point),QPointF(global),Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
    QMouseEvent release(QEvent::MouseButtonRelease,QPointF(point),QPointF(global),Qt::LeftButton,Qt::NoButton,Qt::NoModifier);
    QElapsedTimer clickClock;clickClock.start();
    std::cout<<"unlock-skip: sending press"<<std::endl;
    QApplication::sendEvent(clicked,&press);
    std::cout<<"unlock-skip: sending release"<<std::endl;
    QApplication::sendEvent(clicked,&release);
    std::cout<<"unlock-skip: updating presentation"<<std::endl;
    // Use the same monotonic clock as the click handler's report deadline.
    // No artificial jump toward the five-second unlock deadline.
    s.updateBattlePresentation(s.simulationTime());
    QApplication::processEvents();
    std::cout<<"unlock-skip: checking collective reports"<<std::endl;
    int failures=0;
    for(const auto &id:winners) {
        auto *w=s.windows.value(id);
        if(!w->activeUnlockNotice().isEmpty() || w->battleReport.isEmpty())++failures;
        std::cout<<qPrintable(id)<<" notice="<<!w->activeUnlockNotice().isEmpty()
                 <<" result="<<!w->battleReport.isEmpty()<<"\n";
    }
    check(clickClock.elapsed()<1000,"click skips wait immediately");
    check(failures==0,"click one winner skips ALL unlock waits and shows ALL results");
    return 0;
}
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
    if (arguments.value(1)=="--presentation-regression")
        return dsp::HerobrineScenarioTestAccess::presentationRegression(arguments.value(2));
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
