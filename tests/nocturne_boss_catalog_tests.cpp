#include "Core.h"
#include <QCoreApplication>
#include <QDir>
#include "BossAppearancePolicy.h"
#include "SimulationPolicies.h"
#include <QSet>
#include <cstdlib>
#include <iostream>

static void check(bool ok, const char *message) {
    if (!ok) {
        std::cerr << "FAIL: " << message << '\n';
        std::exit(1);
    }
}

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    dsp::DemonCatalog catalog;
    QString error;
    check(catalog.load(QDir(QStringLiteral(DSP_SOURCE_DIR)).filePath("catalog/demons.json"), &error),
          "active catalog loads");

    const QMap<QString, QSet<QString>> guideBackedKits{
        {"BaalAvatar", {"beast eye", "mahamaon", "holy wrath", "radiance", "megidola"}},
        {"Ahriman", {"agidyne", "maragidyne", "bufudyne", "mabufudyne", "ziodyne", "maziodyne", "zandyne", "mazandyne", "hell's call", "apocalypse", "tentacle", "megidolaon", "dekunda", "dekaja"}},
        {"Noah", {"agidyne", "bufudyne", "ziodyne", "zandyne", "maragidyne", "mabufudyne", "maziodyne", "mazandyne", "dekunda", "dekaja"}},
        {"Kagutsuchi", {"maragidyne", "mabufudyne", "maziodyne", "mazandyne", "megidola", "dekunda", "vast light", "infinite light"}},
        {"FlaurosHallel", {"diarahan", "dekaja", "tetrakarn", "hassohappa", "tarukaja", "makakaja", "rakukaja", "sukukaja", "maragidyne", "mazandyne"}},
        {"OseHallel", {"diarahan", "dragon eye", "dekunda", "dekaja", "tetrakarn", "makarakarn", "rakunda", "chaos blade", "maziodyne", "mabufudyne"}}
    };

    for (auto it = guideBackedKits.cbegin(); it != guideBackedKits.cend(); ++it) {
        const auto *definition = catalog.find(it.key());
        check(definition != nullptr, "guide-listed boss profile exists");
        QSet<QString> declared;
        for (const auto &skill : definition->skills)
            declared.insert(skill);
        const bool hasDistinctiveKit = it.key() == "BaalAvatar" || it.key() == "Ahriman" ||
                                       it.key() == "Noah" || it.key() == "Kagutsuchi";
        if (hasDistinctiveKit)
            check(declared.size() > 1, "final boss is no longer physical-only");
        for (const auto &skill : it.value()) {
            check(declared.contains(skill), "implemented guide-listed action is declared by its boss");
            const auto detail = definition->skillDetails.value(skill).toObject();
            check(!detail.isEmpty(), "declared boss action has executable skill data");
            check(!detail.value("nocturneUnsupported").toBool(), "boss action is not a placeholder declaration");
            check(detail.value("effect").toString("damage") != "passive", "boss active kit contains executable actions");
        }
    }
    check(catalog.find("Ahriman")->skillDetails.value("megidolaon").toObject().value("bossPhase").toInt(-1) == 1 &&
              catalog.find("Ahriman")->skillDetails.value("dekaja").toObject().value("bossPhase").toInt(-1) == 1 &&
              catalog.find("Noah")->skillDetails.value("dekunda").toObject().value("bossPhase").toInt(-1) == 1,
          "phase-two-only actions carry explicit transition metadata");

    using dsp::simulation::bossPhaseVitals;
    const auto ahrimanOpening = bossPhaseVitals("Ahriman", 0);
    const auto ahrimanSecond = bossPhaseVitals("Ahriman", 1);
    const auto noahOpening = bossPhaseVitals("Noah", 0);
    const auto noahSecond = bossPhaseVitals("Noah", 1);
    const auto kagutsuchiOpening = bossPhaseVitals("Kagutsuchi", 0);
    const auto kagutsuchiSecond = bossPhaseVitals("Kagutsuchi", 1);
    check(ahrimanOpening && ahrimanOpening->hp == 6000 && ahrimanOpening->mp == 3000 &&
              ahrimanSecond && ahrimanSecond->hp == 10000 && ahrimanSecond->mp == 6000,
          "Ahriman phase vitals match guide table");
    check(noahOpening && noahOpening->hp == 8000 && noahOpening->mp == 4000 &&
              noahSecond && noahSecond->hp == 15000 && noahSecond->mp == 5000 &&
              kagutsuchiSecond && kagutsuchiSecond->hp == 40000 && kagutsuchiSecond->mp == 10000,
          "Noah and Kagutsuchi phase vitals match guide table");
    check(!bossPhaseVitals("BaalAvatar", 0) && !bossPhaseVitals("Ahriman", 2),
          "single-phase bosses and invalid phase indices do not invent transitions");
    const auto forneusBoss = dsp::simulation::bossAppearanceVitals("Forneus", 0);
    const auto nekomataBoss = dsp::simulation::bossAppearanceVitals("Nekomata", 0);
    const auto eligorBoss = dsp::simulation::bossAppearanceVitals("Eligor", 0);
    const auto matadorBoss = dsp::simulation::bossAppearanceVitals("Matador", 0);
    const auto thorSecond = dsp::simulation::bossAppearanceVitals("Thor", 1);
    const auto motherHarlotBoss = dsp::simulation::bossAppearanceVitals("MotherHarlot", 0);
    const auto bishamontenSecond = dsp::simulation::bossAppearanceVitals("Bishamonten", 1);
    check(forneusBoss && forneusBoss->hp == 500 && forneusBoss->mp == 200 &&
              nekomataBoss && nekomataBoss->hp == 160 && nekomataBoss->mp == 72 &&
              eligorBoss && eligorBoss->hp == 700 && eligorBoss->mp == 200 &&
              matadorBoss && matadorBoss->hp == 1000 && matadorBoss->mp == 500 &&
              thorSecond && thorSecond->hp == 8000 && thorSecond->mp == 3000 &&
              motherHarlotBoss && motherHarlotBoss->hp == 5000 && motherHarlotBoss->mp == 2000 &&
              bishamontenSecond && bishamontenSecond->hp == 20000 && bishamontenSecond->mp == 10000,
          "boss appearance vitals use guide values for opening, repeated and late encounters");
    check(!dsp::simulation::bossAppearanceVitals("Forneus", 1) &&
              !dsp::simulation::bossAppearanceVitals("Forneus", -1) &&
              !dsp::simulation::bossAppearanceVitals("TestCrossover", 0),
          "undocumented appearances, negative indices and crossover profiles keep catalog vitals");
    check(dsp::simulation::pressTurnIconsForTeam(1, true, true) == 2 &&
              dsp::simulation::pressTurnIconsForTeam(3, true, true) == 3 &&
              dsp::simulation::pressTurnIconsForTeam(1, true, false) == 1 &&
              dsp::simulation::pressTurnIconsForTeam(1, false, true) == 1 &&
              dsp::simulation::pressTurnIconsForTeam(0, true, true) == 0,
          "boss sides receive the guide-backed two-icon minimum without changing player/group sides");
    const auto beelBossKit = dsp::simulation::bossAppearanceSkills("Beelzebub");
    check(beelBossKit.value("death flies").value("effect").toString() == "death" &&
              beelBossKit.value("death flies").value("target").toString() == "enemies" &&
              beelBossKit.value("death flies").value("element").toString() == "curse" &&
              beelBossKit.contains("dekunda") && beelBossKit.contains("dekaja") &&
              beelBossKit.contains("focus") && beelBossKit.contains("mazanma") &&
              beelBossKit.contains("mazionga") && beelBossKit.contains("mazandyne") &&
              dsp::simulation::bossAppearanceSkills("Pixie").isEmpty() &&
              dsp::simulation::bossAppearanceSkills("Metatron").contains("dekunda") &&
              dsp::simulation::bossAppearanceSkills("Metatron").contains("dekaja") &&
              dsp::simulation::bossAppearanceSkills("PaleRider").value("dragon eye").value("halfIcons").toInt() == 4 &&
              dsp::simulation::bossAppearanceSkills("PaleRider").value("call evil").value("summon").toString() == "Loa" &&
              dsp::simulation::bossAppearanceSkills("BlackFrost").contains("bufudyne") &&
              dsp::simulation::bossAppearanceSkills("Thor", 0).contains("mazio") &&
              !dsp::simulation::bossAppearanceSkills("Thor", 0).contains("dragon eye") &&
              dsp::simulation::bossAppearanceSkills("Thor", 1).contains("dragon eye") &&
              !dsp::simulation::bossAppearanceSkills("Thor", 1).contains("mazio") &&
              dsp::simulation::bossAppearanceSkills("Daisoujou").value("startle").value("halfIcons").toInt() == 3 &&
              dsp::simulation::bossAppearanceSkills("MotherHarlot").contains("dragon eye") &&
              dsp::simulation::bossAppearanceSkills("Ose").contains("heat wave") &&
              dsp::simulation::bossAppearanceSkills("Ose").contains("sukukaja") &&
              dsp::simulation::bossAppearanceSkills("Ose").value("tetrakarn").value("barrier").toString() == "physical" &&
              dsp::simulation::bossAppearanceSkills("HellBiker").contains("dekunda") &&
              dsp::simulation::bossAppearanceSkills("HellBiker").value("hell throttle").value("halfIcons").toInt() == 3 &&
              dsp::simulation::bossAppearanceSkills("Mizuchi").contains("bufu") &&
              dsp::simulation::bossAppearanceSkills("Mizuchi").contains("mabufu") &&
              dsp::simulation::bossAppearanceSkills("Mizuchi").contains("bufudyne") &&
              dsp::simulation::bossAppearanceSkills("Mizuchi").contains("mabufudyne") &&
              dsp::simulation::bossAppearanceSkills("Mizuchi").contains("glacial blast") &&
              dsp::simulation::bossAppearanceSkills("Mizuchi").value("mirage").value("status").toString() == "panic" &&
              dsp::simulation::bossAppearanceSkills("Surt").contains("beast eye") &&
              dsp::simulation::bossAppearanceSkills("Surt").contains("hell thrust") &&
              dsp::simulation::bossAppearanceSkills("Mada").contains("beast eye") &&
              dsp::simulation::bossAppearanceSkills("Mada").value("gathering").value("summon").toString() == "Pazuzu" &&
              dsp::simulation::bossAppearanceSkills("Trumpeter").value("evil melody").value("target").toString() == "enemies" &&
              dsp::simulation::bossAppearanceSkills("Mot").value("avenge").value("effect").toString() == "passive" &&
              dsp::simulation::bossAppearanceSkills("Mitra").contains("dragon eye") &&
              dsp::simulation::bossAppearanceSkills("Mitra").value("holy wrath").value("hpDamagePercent").toInt() == 50 &&
              dsp::simulation::bossAppearanceSkills("Noah").value("aurora").value("effect").toString() == "affinityShift" &&
              dsp::simulation::bossAppearanceSkills("Noah").value("domination").value("status").toString() == "charm" &&
              dsp::simulation::bossAppearanceSkills("Noah").value("domination").value("bossPhase").toInt() == 1 &&
              dsp::simulation::bossAppearanceSkills("Forneus").contains("bufu") &&
              dsp::simulation::bossAppearanceSkills("Forneus").contains("mabufu") &&
              dsp::simulation::bossAppearanceSkills("Forneus").value("icy death").value("status").toString() == "freeze" &&
              dsp::simulation::bossAppearanceSkills("Eligor").value("gathering").value("summons").toArray() ==
                  QJsonArray{"Dis", "Yaka", "Incubus"},
          "Beelzebub's guide-listed boss-only Death Flies, support and elemental actions are present");
    check(catalog.find("BaalAvatar")->skillDetails.value("beast eye").toObject().value("halfIcons").toInt() == 2 &&
              catalog.find("OseHallel")->skillDetails.value("dragon eye").toObject().value("halfIcons").toInt() == 4 &&
              catalog.find("Ahriman")->skillDetails.value("hell's call").toObject().value("deathIgnoresAffinity").toBool() &&
              catalog.find("Ahriman")->skillDetails.value("tentacle").toObject().value("hpPercent").toInt() == 30 &&
              catalog.find("Kagutsuchi")->skillDetails.value("infinite light").toObject().value("element").toString() == "almighty",
          "eye skills add source-described press icons, Hell's Call is instant death, and special boss details are present");

    const auto bossHasMoves = [&](const QString &bossId, int appearance, const QStringList &moves) {
        dsp::DemonManager fixture(catalog);
        fixture.limit = 2;
        const auto target = fixture.summon("Pixie", {});
        const auto boss = fixture.summon(bossId, {});
        if (target.isEmpty() || boss.isEmpty()) {
            std::cerr << bossId.toStdString() << ": fixture summon failed\n";
            return false;
        }
        fixture.instances[boss].stats.level = 99;
        fixture.instances[boss].stats.speed = 999;
        fixture.instances[boss].tactic = "manual";
        dsp::TeamBattleController controller(fixture, catalog, [](quint32) { return 0u; });
        if (!controller.start({target}, {boss}, &error, false, true, appearance) ||
            !controller.awaitingManual() || controller.currentActor() != boss) {
            std::cerr << bossId.toStdString() << " appearance " << appearance
                      << ": no boss turn (" << error.toStdString() << ")\n";
            return false;
        }
        const auto actions = controller.manualMoves();
        return std::all_of(moves.cbegin(), moves.cend(), [&](const QString &move) {
            if (actions.contains(move)) return true;
            std::cerr << bossId.toStdString() << " appearance " << appearance
                      << ": missing " << move.toStdString() << '\n';
            return false;
        });
    };
    const auto bossLacksMoves = [&](const QString &bossId, int appearance, const QStringList &moves) {
        dsp::DemonManager fixture(catalog);
        fixture.limit = 2;
        const auto target = fixture.summon("Pixie", {});
        const auto boss = fixture.summon(bossId, {});
        if (target.isEmpty() || boss.isEmpty()) return false;
        fixture.instances[boss].stats.level = 99;
        fixture.instances[boss].stats.speed = 999;
        fixture.instances[boss].tactic = "manual";
        dsp::TeamBattleController controller(fixture, catalog, [](quint32) { return 0u; });
        if (!controller.start({target}, {boss}, &error, false, true, appearance) ||
            !controller.awaitingManual() || controller.currentActor() != boss) return false;
        const auto actions = controller.manualMoves();
        return std::all_of(moves.cbegin(), moves.cend(), [&](const QString &move) {
            if (!actions.contains(move)) return true;
            std::cerr << bossId.toStdString() << " appearance " << appearance << ": unexpected "
                      << move.toStdString() << '\n';
            return false;
        });
    };
    check(bossHasMoves("Eligor", 0, {"beast eye", "gathering", "rampage", "rakukaja", "mudo"}) &&
              bossHasMoves("Nekomata", 0, {"marin karin", "feral claw"}) &&
              bossHasMoves("FlaurosHallel", 0, {"diarahan", "dekaja", "tetrakarn", "hassohappa", "tarukaja", "makakaja", "rakukaja", "sukukaja", "maragidyne", "mazandyne"}) &&
              bossHasMoves("OseHallel", 0, {"diarahan", "dragon eye", "dekunda", "dekaja", "tetrakarn", "makarakarn", "rakunda", "chaos blade", "maziodyne", "mabufudyne"}) &&
              bossHasMoves("Ose", 0, {"heat wave", "sukukaja", "tetrakarn"}) &&
              bossHasMoves("HellBiker", 0, {"dekunda", "hell throttle"}) &&
              bossHasMoves("Mizuchi", 0, {"dekunda", "bufu", "mabufu", "bufudyne", "mabufudyne", "glacial blast", "mirage"}) &&
              bossHasMoves("Surt", 0, {"beast eye", "dekunda", "hell thrust"}) &&
              bossHasMoves("Mada", 0, {"beast eye"}) &&
              bossHasMoves("Mitra", 0, {"dragon eye", "holy wrath"}) &&
              bossHasMoves("Mada", 0, {"gathering"}) &&
              bossHasMoves("Trumpeter", 0, {"evil melody"}) &&
              bossHasMoves("Noah", 0, {"aurora"}) &&
              bossHasMoves("Matador", 0, {"beast eye"}) &&
              bossHasMoves("KinKi", 0, {"dragon eye", "beast eye", "dekunda", "blight", "hell thrust", "mighty gust", "heat wave", "tarukaja", "tarunda", "rakunda"}) &&
              bossHasMoves("SuiKi", 0, {"dragon eye", "beast eye", "ice breath", "bufula", "hell thrust", "focus"}) &&
              bossHasMoves("FuuKi", 0, {"dragon eye", "beast eye", "hell thrust", "mazan", "zanma", "makakaja"}) &&
              bossHasMoves("OngyoKi", 0, {"dragon eye", "dekunda", "evil gaze", "stasis blade", "tarukaja", "sukukaja", "replicate"}) &&
              bossHasMoves("Bishamonten", 0, {"hassohappa", "prominence", "holy wrath", "focus", "diarahan"}) &&
              bossHasMoves("Bishamonten", 1, {"dragon eye", "dekaja", "debilitate", "tempest", "tarukaja", "makakaja", "hellfire", "agidyne", "maragidyne", "prominence", "megidolaon"}) &&
              bossLacksMoves("Bishamonten", 0, {"megidolaon", "thunderclap"}) &&
              bossLacksMoves("Bishamonten", 1, {"hassohappa", "holy wrath", "diarahan"}) &&
              bossHasMoves("Dante", 0, {"e & i", "rebellion", "holy star", "provoke", "bullet time"}) &&
              bossLacksMoves("Dante", 0, {"stinger", "showtime", "twosome time"}) &&
              bossHasMoves("Dante", 1, {"bullet time", "stinger", "showtime", "whirlwind", "roundtrip"}) &&
              bossHasMoves("RaidouKuzunohaXIV", 0, {"boogie-woogie", "enter yoshitsune", "provoke", "raptor guardian", "mokoi boomerang"}) &&
              bossLacksMoves("RaidouKuzunohaXIV", 0, {"tekisatsu", "jiraiya dance", "hitokoto storm"}) &&
              bossHasMoves("RaidouKuzunohaXIV", 1, {"raptor guardian", "mokoi boomerang", "tekisatsu", "jiraiya dance", "hitokoto storm", "mishaguji raiden"}) &&
              bossHasMoves("Clotho", 0, {"mahama", "marin karin", "dia", "diarama"}) &&
              bossHasMoves("Clotho", 1, {"dekunda", "dia", "media", "mediarama", "diarama", "marin karin"}) &&
              bossLacksMoves("Clotho", 1, {"mahama"}) &&
              bossHasMoves("Lachesis", 0, {"rakunda", "tarukaja", "rakukaja", "tetrakarn", "makarakarn"}) &&
              bossHasMoves("Lachesis", 1, {"rakunda", "makakaja", "rakukaja", "tetrakarn", "makarakarn"}) &&
              bossLacksMoves("Lachesis", 1, {"tarukaja"}) &&
              bossHasMoves("Atropos", 1, {"agilao", "bufula", "zionga", "zanma", "maragion", "mabufula", "mazionga", "mazanma"}) &&
              bossLacksMoves("Atropos", 1, {"megidola"}) &&
              bossHasMoves("Uriel", 0, {"beast eye", "prominence", "megidola"}) &&
              bossHasMoves("Gabriel", 0, {"holy wrath", "radiance", "maziodyne"}) &&
              bossHasMoves("Raphael", 0, {"diarahan", "tetrakarn", "makarakarn", "stasis blade"}) &&
              bossLacksMoves("Gabriel", 0, {"samarecarm"}) &&
              bossHasMoves("Orthrus", 0, {"fire breath", "stun claw", "maragi", "agilao", "maragion", "agidyne"}) &&
              bossHasMoves("Yaksini", 0, {"mazan", "zanma", "mazanma", "zandyne"}) &&
              bossHasMoves("Daisoujou", 0, {"mamudoon", "mahamaon", "startle", "meditation", "preach"}) &&
              bossHasMoves("Berith", 0, {"heat wave", "hellfire", "maragi"}) &&
              bossHasMoves("Kaiwan", 0, {"mudo", "mamudo", "evil gaze", "deathtouch"}) &&
              bossHasMoves("Aciel", 0, {"dragon eye", "dekunda", "dekaja", "sol niger", "tempest", "mana drain"}) &&
              bossHasMoves("Skadi", 0, {"dragon eye", "dekunda", "dekaja", "mazandyne", "tarukaja", "rakukaja", "earthquake", "thunderclap", "makajamon"}) &&
              bossHasMoves("Futomimi", 0, {"war cry", "focus", "lunge", "dormina"}) &&
              bossHasMoves("Samael", 0, {"beast eye", "dekaja", "dekunda", "rakukaja", "god's curse", "maragidyne", "megidola", "megidolaon"}) &&
              bossHasMoves("Zouchouten", 0, {"dragon eye", "beast eye", "tarunda", "rakunda", "tarukaja", "makakaja", "rakukaja", "focus", "ziodyne", "maziodyne", "bolt storm", "megidolaon", "life drain"}) &&
              bossHasMoves("Koumokuten", 0, {"dragon eye", "focus", "deathbound", "berserk", "makakaja", "rakukaja", "rakunda", "megidolaon", "zandyne", "mazandyne", "wind cutter"}) &&
              bossHasMoves("Jikokuten", 0, {"dragon eye", "beast eye", "tetrakarn", "focus", "tarukaja", "makakaja", "rakukaja", "tarunda", "bufudyne", "mabufudyne", "glacial blast", "megidolaon", "rakunda"}) &&
              bossHasMoves("Girimekhala", 0, {"dekunda", "beast eye", "tarukaja", "sukukaja", "rakunda",
                                             "panic voice", "binding cry", "blight", "toxic cloud"}) &&
              bossHasMoves("Sakahagi", 0, {"maragion", "mabufula", "mazionga", "mazanma", "panic voice"}) &&
              bossLacksMoves("Sakahagi", 0, {"war cry"}) &&
              bossHasMoves("Trumpeter", 0, {"holy melody", "evil melody", "dekaja", "makakaja", "megidolaon",
                                           "maragidyne", "mabufudyne", "maziodyne", "mazandyne"}) &&
              bossHasMoves("MotherHarlot", 0, {"dragon eye", "dekunda", "focus", "makajamon", "death lust",
                                              "beast roar", "bolt storm", "maziodyne"}) &&
              bossHasMoves("FuuKi", 0, {"berserk", "tempest", "zandyne", "tornado", "makakaja"}) &&
              bossLacksMoves("FuuKi", 0, {"mazandyne"}) &&
              bossHasMoves("Ahriman", 0, {"agidyne", "mazandyne", "hell's call"}) &&
              bossLacksMoves("Ahriman", 0, {"apocalypse", "tentacle", "megidolaon", "dekunda", "dekaja"}) &&
              bossHasMoves("Noah", 0, {"aurora", "agidyne", "bufudyne", "ziodyne", "zandyne"}) &&
              bossLacksMoves("Noah", 0, {"maragidyne", "mabufudyne", "maziodyne", "mazandyne", "dekunda", "dekaja"}) &&
              bossLacksMoves("Noah", 0, {"domination"}) &&
              bossLacksMoves("Kagutsuchi", 0, {"dragon eye", "infinite light"}) &&
              bossHasMoves("Forneus", 0, {"icy death"}) &&
              bossHasMoves("WhiteRider", 0, {"summon angel"}) &&
              bossHasMoves("RedRider", 0, {"summon soldier"}),
          "documented boss actions are selectable in their intended appearances");

    dsp::DemonManager moiraeManager(catalog);
    moiraeManager.limit = 4;
    const auto moiraeTarget = moiraeManager.summon("Pixie", {});
    const auto clotho = moiraeManager.summon("Clotho", {});
    const auto lachesis = moiraeManager.summon("Lachesis", {});
    const auto atropos = moiraeManager.summon("Atropos", {});
    check(!moiraeTarget.isEmpty() && !clotho.isEmpty() && !lachesis.isEmpty() && !atropos.isEmpty(),
          "Moirae fixture uses the full sibling formation");
    for (const auto &id : {clotho, lachesis, atropos})
        moiraeManager.instances[id].tactic = "attack";
    moiraeManager.instances[atropos].stats.hp = 100;
    dsp::TeamBattleController moiraeBattle(moiraeManager, catalog, [](quint32) { return 0u; });
    check(moiraeBattle.start({moiraeTarget}, {clotho, lachesis, atropos}, &error, false, true),
          "the full formation selects the team versions even with no previous victory");
    const auto clothoAction = dsp::CombatAI{}.choose(moiraeBattle, clotho);
    const auto lachesisAction = dsp::CombatAI{}.choose(moiraeBattle, lachesis);
    const auto atroposAction = dsp::CombatAI{}.choose(moiraeBattle, atropos);
    check(QStringList{"dia", "diarama", "media", "mediarama"}.contains(clothoAction.skill) &&
              clothoAction.target == atropos,
          "Clotho prioritizes healing an injured sister");
    check(lachesisAction.skill == "makakaja", "Lachesis uses the group support kit on the first team encounter");
    check(atroposAction.skill == "agilao", "Atropos uses her offensive elemental kit");

    using dsp::simulation::bossAppearanceAffinity;
    check(bossAppearanceAffinity("Matador", "force") == QString("null") &&
              bossAppearanceAffinity("Gabriel", "ice") == QString("resist") &&
              bossAppearanceAffinity("Raphael", "expel") == QString("repel") &&
              bossAppearanceAffinity("Uriel", "physical") == QString("normal") &&
              bossAppearanceAffinity("BlackRider", "ice") == QString("drain") &&
              bossAppearanceAffinity("Mizuchi", "physical") == QString("normal") &&
              bossAppearanceAffinity("Mizuchi", "fire") == QString("weak") &&
              bossAppearanceAffinity("Mizuchi", "ice") == QString("null") &&
              bossAppearanceAffinity("Mizuchi", "elec") == QString("drain") &&
              bossAppearanceAffinity("Nekomata", "force") == QString("drain") &&
              bossAppearanceAffinity("Nekomata", "elec") == QString("weak") &&
              bossAppearanceAffinity("BlackFrost", "physical") == QString("resist") &&
              bossAppearanceAffinity("Ahriman", "death") == QString("repel") &&
              !bossAppearanceAffinity("Mario", "fire").has_value() &&
              !bossAppearanceAffinity("Ahriman", "almighty").has_value(),
          "boss affinities are taken from the documented columns for the appearance");

    const QMap<QString, QString> originalDspBossOpenings{
        {"EnderDragon", "bafo do fim"}, {"MasterHand", "mao esmagadora"},
        {"Cyberdemon", "lanca-foguetes infernal"}, {"SpiderMastermind", "rajada mecanica"}
    };
    for (auto it = originalDspBossOpenings.cbegin(); it != originalDspBossOpenings.cend(); ++it) {
        dsp::DemonManager fixture(catalog);
        fixture.limit = 2;
        const auto targetId = fixture.summon("Pixie", {});
        const auto bossId = fixture.summon(it.key(), {});
        check(!targetId.isEmpty() && !bossId.isEmpty(), "crossover opening uses the production roster");
        fixture.instances[bossId].stats.speed = 999;
        fixture.instances[bossId].tactic = "attack";
        dsp::TeamBattleController battle(fixture, catalog, [](quint32) { return 0u; });
        check(battle.start({targetId}, {bossId}, &error, false, true), "crossover boss encounter starts");
        check(battle.step().skill == it.value(), "crossover boss opens with its existing characteristic skill");
    }

    dsp::DemonManager provokeManager(catalog);
    provokeManager.limit = 2;
    const auto provokeTarget = provokeManager.summon("Pixie", {});
    const auto raidou = provokeManager.summon("RaidouKuzunohaXIV", {});
    check(!provokeTarget.isEmpty() && !raidou.isEmpty(), "Provoke fixture summons production profiles");
    auto &raidouUnit = provokeManager.instances[raidou];
    raidouUnit.stats.speed = 999;
    const auto raidouMaxMp = raidouUnit.maxMp(*catalog.find("RaidouKuzunohaXIV"));
    raidouUnit.stats.mp = raidouMaxMp - 3;
    raidouUnit.tactic = "manual";
    dsp::TeamBattleController provokeBattle(provokeManager, catalog, [](quint32) { return 0u; });
    check(provokeBattle.start({provokeTarget}, {raidou}, &error, false, true) &&
              provokeBattle.step(dsp::CombatChoice{"provoke", provokeTarget}).skill == "provoke",
          "Raidou executes his guide-listed Provoke");
    for (int frame = 0; frame < 12 && provokeBattle.busy(); ++frame) {
        provokeManager.advance(2.0);
        provokeBattle.advance();
    }
    const auto provokeStages = provokeBattle.combatModifiers(provokeTarget);
    check(provokeManager.instances[raidou].stats.mp == raidouMaxMp &&
              provokeStages[0] == 2 && provokeStages[2] == -1,
          "Provoke restores MP up to the boss maximum and applies both stat changes");

    const auto bossSummons = [&](const QString &bossId, const QString &move, const QString &summonedSpecies,
                                 int expectedCount, int expectedHp, int expectedMp, bool automatic) {
        dsp::DemonManager fixture(catalog);
        fixture.limit = 2 + expectedCount;
        const auto target = fixture.summon("Pixie", {});
        const auto boss = fixture.summon(bossId, {});
        fixture.instances[boss].stats.level = 99;
        fixture.instances[boss].stats.speed = 999;
        fixture.instances[boss].tactic = automatic ? "attack" : "manual";
        dsp::TeamBattleController controller(fixture, catalog, [](quint32) { return 0u; });
        if (target.isEmpty() || boss.isEmpty() ||
            !controller.start({target}, {boss}, &error, false, true) ||
            controller.currentActor() != boss) return false;
        if (!automatic && !controller.manualMoves().contains(move)) return false;
        const auto event = automatic ? controller.step() : controller.step(dsp::CombatChoice{move, boss});
        if (event.skill != move) return false;
        for (int frame = 0; frame < 12 && controller.busy(); ++frame) {
            fixture.advance(2.0);
            controller.advance();
        }
        int count = 0;
        for (auto it = fixture.instances.cbegin(); it != fixture.instances.cend(); ++it) {
            if (it->species != summonedSpecies) continue;
            if (it->playerOwned || controller.encounterTeam(it.key()) != 2) return false;
            if (expectedHp > 0 &&
                (it->stats.hp != expectedHp || it->stats.mp != expectedMp ||
                 it->maxHp(*catalog.find(summonedSpecies)) != expectedHp ||
                 it->maxMp(*catalog.find(summonedSpecies)) != expectedMp)) return false;
            ++count;
        }
        return count == expectedCount;
    };
    check(bossSummons("WhiteRider", "summon angel", "Virtue", 2, 400, 174, true),
          "White Rider opens with a pair of enemy Virtue");
    check(bossSummons("RedRider", "summon soldier", "Power", 2, 320, 126, true),
          "Red Rider opens with a pair of enemy Power");
    check(bossSummons("BlackRider", "call souls", "Legion", 2, 546, 180, true),
          "Black Rider opens with a pair of enemy Legion");
    check(bossSummons("PaleRider", "call evil", "Loa", 2, 414, 225, true),
          "Pale Rider opens with a pair of enemy Loa");
    check(bossSummons("Mada", "gathering", "Pazuzu", 1, 0, 0, false),
          "Mada's manual Gathering calls an enemy Pazuzu");

    dsp::DemonManager eligorManager(catalog);
    eligorManager.limit = 5;
    const auto eligorTarget = eligorManager.summon("Pixie", {});
    const auto eligor = eligorManager.summon("Eligor", {});
    check(!eligorTarget.isEmpty() && !eligor.isEmpty(), "Eligor battle fixture loads the production profile");
    eligorManager.instances[eligor].stats.level = 99;
    eligorManager.instances[eligor].stats.speed = 999;
    eligorManager.instances[eligor].tactic = "manual";
    dsp::TeamBattleController eligorBattle(eligorManager, catalog, [](quint32) { return 0u; });
    check(eligorBattle.start({eligorTarget}, {eligor}, &error, false, true) &&
              eligorBattle.manualMoves().contains("gathering") &&
              eligorBattle.step(dsp::CombatChoice{"gathering", eligor}).skill == "gathering",
          "Eligor's documented Gathering is available and executes in the real controller");
    for (int frame = 0; frame < 12 && eligorBattle.busy(); ++frame) {
        eligorManager.advance(2.0);
        eligorBattle.advance();
    }
    QSet<QString> eligorHelpers;
    for (auto it = eligorManager.instances.cbegin(); it != eligorManager.instances.cend(); ++it) {
        if (it.key() == eligorTarget || it.key() == eligor) continue;
        check(!it->playerOwned && eligorBattle.encounterTeam(it.key()) == 2,
              "Eligor's Gathering creates temporary enemy reinforcements");
        eligorHelpers.insert(it->species);
    }
    check(eligorHelpers == QSet<QString>{"Dis", "Yaka", "Incubus"},
          "Eligor's Gathering summons the three named reinforcements");

    dsp::DemonManager mirrorManager(catalog);
    mirrorManager.limit = 4;
    const auto mirrorHero = mirrorManager.summon("Pixie", {});
    const auto mirrorBoss = mirrorManager.summon("OngyoKi", {});
    check(!mirrorHero.isEmpty() && !mirrorBoss.isEmpty(), "mirror fixture summons production profiles");
    mirrorManager.instances[mirrorHero].tactic = "manual";
    mirrorManager.instances[mirrorHero].stats.attack = 999;
    mirrorManager.instances[mirrorBoss].tactic = "manual";
    mirrorManager.instances[mirrorBoss].stats.speed = 999;
    mirrorManager.instances[mirrorBoss].setEncounterVitals(5500, 1500);
    auto expectedMirrorWinner = mirrorManager.instances.value(mirrorHero);
    expectedMirrorWinner.gainExperience(*catalog.find("Pixie"), dsp::simulation::battleExperienceReward(
        mirrorManager.instances[mirrorBoss].stats.level, 1, 0, true));
    dsp::TeamBattleController mirrorBattle(mirrorManager, catalog, [](quint32) { return 0u; });
    check(mirrorBattle.start({mirrorHero}, {mirrorBoss}, &error, false, true) &&
              mirrorBattle.manualMoves().value("replicate") == QStringList{mirrorBoss} &&
              mirrorBattle.step(dsp::CombatChoice{"replicate", mirrorBoss}).skill == "replicate",
          "Ongyo-Ki uses Replicate on himself");
    const auto settleMirrorMove = [&] {
        for (int frame = 0; frame < 12 && mirrorBattle.busy(); ++frame) {
            mirrorManager.advance(2.0);
            mirrorBattle.advance();
        }
    };
    settleMirrorMove();
    QStringList mirrorIds;
    for (auto it = mirrorManager.instances.cbegin(); it != mirrorManager.instances.cend(); ++it) {
        if (it.key() == mirrorBoss || it->species != "OngyoKi") continue;
        check(it->stats.hp == 1 && !it->playerOwned && mirrorBattle.encounterTeam(it.key()) == 2,
              "mirror is a temporary enemy target");
        mirrorIds.append(it.key());
    }
    check(mirrorIds.size() == 2, "Replicate creates two mirrors without adding a catalog species");
    const auto passOngyoTurn = [&] {
        for (int turn = 0; turn < 4 && mirrorBattle.currentActor() == mirrorBoss; ++turn) {
            check(mirrorBattle.step(dsp::CombatChoice{"pass", mirrorBoss}).actor == mirrorBoss,
                  "mirrors never receive an action during Ongyo-Ki's side");
            settleMirrorMove();
        }
        check(mirrorBattle.currentActor() == mirrorHero, "player receives the next action");
    };
    passOngyoTurn();
    check(mirrorBattle.step(dsp::CombatChoice{"physical", mirrorIds.first()}).actor == mirrorHero,
          "a mirror can be targeted through the normal attack flow");
    settleMirrorMove();
    check(mirrorBattle.wasDefeated(mirrorIds.first()) && mirrorManager.instances[mirrorBoss].stats.hp == 5500 &&
              mirrorBattle.currentActor() == mirrorBoss && mirrorBattle.fullIcons() == 2,
          "hitting a mirror breaks it, spends the turn and never increases the boss's icon count");
    passOngyoTurn();
    mirrorManager.instances[mirrorBoss].stats.hp = 1;
    check(mirrorBattle.step(dsp::CombatChoice{"physical", mirrorBoss}).actor == mirrorHero,
          "the real boss remains a valid target");
    settleMirrorMove();
    check(mirrorBattle.result() == "Time A venceu" &&
              mirrorManager.instances[mirrorHero].stats.level == expectedMirrorWinner.stats.level &&
              mirrorManager.instances[mirrorHero].experience == expectedMirrorWinner.experience &&
              (!mirrorManager.instances.contains(mirrorIds.last()) ||
               mirrorManager.instances[mirrorIds.last()].stats.hp == 0),
          "the last mirror vanishes when Ongyo-Ki falls and grants no experience");

    dsp::DemonManager zoaManager(catalog);
    zoaManager.limit = 4;
    const auto zoaAttacker = zoaManager.summon("Pixie", {});
    const auto albion = zoaManager.summon("Albion", {});
    const auto luva = zoaManager.summon("Luvah", {});
    check(!zoaAttacker.isEmpty() && !albion.isEmpty() && !luva.isEmpty(), "the Conjuration fixture loads the real Zoas");
    zoaManager.instances[zoaAttacker].tactic = "manual";
    zoaManager.instances[zoaAttacker].stats.speed = 999;
    zoaManager.instances[zoaAttacker].stats.attack = 999;
    zoaManager.instances[albion].tactic = "attack";
    zoaManager.instances[luva].stats.hp = 1;
    zoaManager.instances[luva].playerOwned = false;
    dsp::TeamBattleController zoaBattle(zoaManager, catalog, [](quint32) { return 0u; });
    check(zoaBattle.start({zoaAttacker}, {albion, luva}, &error, false, true) &&
              zoaBattle.step(dsp::CombatChoice{"physical", luva}).actor == zoaAttacker,
          "the attacker knocks out a Zoa through the combat controller");
    const auto settleZoaMove = [&] {
        for (int frame = 0; frame < 12 && zoaBattle.busy(); ++frame) {
            zoaManager.advance(2.0);
            zoaBattle.advance();
        }
    };
    settleZoaMove();
    for (int turn = 0; turn < 4 && zoaBattle.currentActor() == zoaAttacker; ++turn) {
        zoaBattle.step(dsp::CombatChoice{"pass", zoaAttacker});
        settleZoaMove();
    }
    const auto conjuration = zoaBattle.step();
    check(conjuration.actor == albion && conjuration.skill == "conjuration" && conjuration.target == luva,
          "Albion prioritizes Conjuration for a defeated Zoa slot");
    settleZoaMove();
    const auto restoredZoa = std::find_if(zoaManager.instances.cbegin(), zoaManager.instances.cend(),
        [&](const dsp::DemonInstance &unit) { return unit.species == "Luvah" && unit.id != luva; });
    check(restoredZoa != zoaManager.instances.cend() && restoredZoa->stats.hp > 0 &&
              !restoredZoa->playerOwned && zoaBattle.encounterTeam(restoredZoa->id) == 2,
          "Conjuration restores the Zoa on the enemy team without entering the player roster");

    dsp::DemonManager matadorManager(catalog);
    matadorManager.limit = 2;
    const auto matadorTarget = matadorManager.summon("Pixie", {});
    const auto matador = matadorManager.summon("Matador", {});
    matadorManager.instances[matador].stats.speed = 999;
    matadorManager.instances[matador].tactic = "attack";
    dsp::TeamBattleController matadorBattle(matadorManager, catalog, [](quint32) { return 0u; });
    check(matadorBattle.start({matadorTarget}, {matador}, &error, false, true),
          "automatic Matador fixture starts");
    const int matadorMp = matadorManager.instances[matador].stats.mp;
    matadorManager.instances[matador].stats.mp = 0;
    check(dsp::CombatAI{}.choose(matadorBattle, matador).skill != "red capote",
          "Matador cannot open with Red Capote without enough MP");
    matadorManager.instances[matador].stats.mp = matadorMp;
    check(matadorBattle.step().skill == "red capote",
          "Matador's automatic boss tactic opens with Red Capote");

    const auto bossAttackHp = [&](const QString &bossSpecies, const QString &skill, const QString &targetSpecies,
                                  const QString &status = QString{}, QString *inflictedStatus = nullptr) {
        dsp::DemonManager fixture(catalog);
        fixture.limit = 2;
        const auto targetId = fixture.summon(targetSpecies, {});
        const auto bossId = fixture.summon(bossSpecies, {});
        check(!targetId.isEmpty() && !bossId.isEmpty(), "boss attack fixture summons production profiles");
        fixture.instances[targetId].setEncounterVitals(1000, 100);
        fixture.instances[bossId].stats.speed = 999;
        fixture.instances[bossId].tactic = "manual";
        dsp::TeamBattleController attack(fixture, catalog, [](quint32) { return 0u; });
        check(attack.start({targetId}, {bossId}, &error, false, true) &&
                  attack.currentActor() == bossId && attack.manualMoves().value(skill).contains(targetId),
              "the documented boss attack can target the fixture");
        if (!status.isEmpty())
            check(attack.applyItemCondition(targetId, status, "self", 3).contains(targetId),
                  "fixture applies the prerequisite status");
        check(attack.step(dsp::CombatChoice{skill, targetId}).skill == skill, "boss executes the selected attack");
        for (int frame = 0; frame < 12 && attack.busy(); ++frame) {
            fixture.advance(2.0);
            attack.advance();
        }
        if (inflictedStatus)
            *inflictedStatus = attack.status(targetId);
        return fixture.instances.contains(targetId) ? fixture.instances[targetId].stats.hp : 0;
    };
    check(bossAttackHp("BlackRider", "soul divide", "Pixie") == 500,
          "Soul Divide removes half of a target's current HP");
    check(bossAttackHp("WhiteRider", "god's bow", "Pixie") == 0 &&
              bossAttackHp("WhiteRider", "god's bow", "Dante") == 1000,
          "God's Bow defeats a vulnerable target and respects catalog Expel immunity");
    check(bossAttackHp("PaleRider", "eternal rest", "Pixie") == 1000 &&
              bossAttackHp("PaleRider", "eternal rest", "Pixie", "sleep") == 0,
          "Eternal Rest requires the target to be asleep");
    const int healthyAfterPestilence = bossAttackHp("PaleRider", "pestilence", "Pixie");
    check(healthyAfterPestilence > 0 && healthyAfterPestilence < 1000 &&
              bossAttackHp("PaleRider", "pestilence", "Pixie", "poison") == 0,
          "Pestilence deals normal damage and defeats a target already poisoned");
    check(bossAttackHp("Aciel", "sol niger", "Pixie") == 1,
          "Sol Niger leaves one HP through the normal battle resolver");
    QString afflicted;
    check(bossAttackHp("Samael", "god's curse", "Pixie", {}, &afflicted) == 1000 &&
              afflicted == "sleep",
          "God's Curse applies a seeded ailment without direct damage");
    check(bossAttackHp("Daisoujou", "preach", "Pixie", {}, &afflicted) < 1000 &&
              afflicted == "sleep",
          "Preach deals damage and rolls one of its documented secondary ailments");

    dsp::DemonManager flyManager(catalog);
    flyManager.limit = 3;
    const auto flyHero = flyManager.summon("DemiFiend", QPoint(40, 60));
    const auto flyAlly = flyManager.summon("Pixie", {});
    const auto flyBoss = flyManager.summon("BaalAvatar", {});
    check(!flyHero.isEmpty() && !flyAlly.isEmpty() && !flyBoss.isEmpty(),
          "Bael's Bane fixture uses the real protagonist and asset catalog");
    for (const auto &id : {flyHero, flyAlly, flyBoss})
        flyManager.instances[id].tactic = "manual";
    flyManager.instances[flyHero].experience = 3;
    flyManager.instances[flyBoss].stats.speed = 999;
    const auto originalHero = flyManager.instances.value(flyHero);
    dsp::TeamBattleController flyBattle(flyManager, catalog, [](quint32) { return 0u; });
    check(flyBattle.start({flyHero, flyAlly}, {flyBoss}, &error, false, true) &&
              flyBattle.currentActor() == flyBoss &&
              flyBattle.manualMoves().value("bael's bane") == QStringList{flyHero},
          "Bael's Bane only offers the protagonist for this auxiliary form");
    check(flyBattle.applyItemCondition(flyHero, "poison", "self", 3) == QStringList{flyHero},
          "a separate ailment is already active before transformation");
    flyBattle.applyItemStage(flyHero, "attack", 1);
    check(flyBattle.step(dsp::CombatChoice{"bael's bane", flyHero}).skill == "bael's bane",
          "Baal Avatar uses Bael's Bane on Demi-Fiend");
    const auto settleFlyMove = [&] {
        for (int frame = 0; frame < 12 && flyBattle.busy(); ++frame) {
            flyManager.advance(2.0);
            flyBattle.advance();
        }
    };
    settleFlyMove();
    const auto &changedHero = flyManager.instances[flyHero];
    check(flyBattle.battleForm(flyHero) == "ProtagonistMosca" &&
              flyBattle.battleForm(flyAlly).isEmpty() && flyManager.instances.size() == 3 &&
              changedHero.id == originalHero.id && changedHero.species == originalHero.species &&
              changedHero.position == originalHero.position && changedHero.experience == originalHero.experience &&
              changedHero.stats.hp == originalHero.stats.hp && changedHero.stats.mp == originalHero.stats.mp &&
              changedHero.stats.level == originalHero.stats.level && flyBattle.encounterTeam(flyHero) == 1 &&
              flyBattle.status(flyHero) == "poison" && flyBattle.combatModifiers(flyHero)[0] == 1,
          "the Fly form preserves the protagonist instance, resources, stages and independent ailment");
    int flyHeroTurns = 0;
    for (int turn = 0; turn < 10 && !flyBattle.battleForm(flyHero).isEmpty(); ++turn) {
        const auto actor = flyBattle.currentActor();
        check(flyBattle.awaitingManual(), "form expiration fixture is ready for the next manual turn");
        flyHeroTurns += actor == flyHero;
        flyBattle.step(dsp::CombatChoice{"pass", actor});
        settleFlyMove();
    }
    check(flyHeroTurns == 2 && flyBattle.battleForm(flyHero).isEmpty(),
          "the protagonist returns to the original form after two of his own turns");

    dsp::DemonManager phaseManager(catalog);
    phaseManager.limit = 2;
    const auto phaseTarget = phaseManager.summon("Pixie", {});
    const auto phaseBoss = phaseManager.summon("Kagutsuchi", {});
    check(!phaseTarget.isEmpty() && !phaseBoss.isEmpty(), "the Kagutsuchi phase fixture loads the boss");
    phaseManager.instances[phaseBoss].stats.speed = 999;
    phaseManager.instances[phaseBoss].tactic = "manual";
    dsp::TeamBattleController phaseBattle(phaseManager, catalog, [](quint32) { return 0u; });
    check(phaseBattle.start({phaseTarget}, {phaseBoss}, &error, false, true) &&
              phaseBattle.kagutsuchiPhase() == 0 &&
              phaseBattle.manualMoves().value("phase shift").contains(phaseBoss),
          "Phase Shift is available at the beginning of the Kagutsuchi cycle");
    const int initialPhaseMp = phaseManager.instances[phaseBoss].stats.mp;
    const int initialPhaseIcons = phaseBattle.fullIcons();
    check(phaseBattle.step(dsp::CombatChoice{"phase shift", phaseBoss}).skill == "phase shift",
          "Kagutsuchi executes Phase Shift");
    for (int frame = 0; frame < 12 && phaseBattle.busy(); ++frame) {
        phaseManager.advance(2.0);
        phaseBattle.advance();
    }
    check(phaseBattle.kagutsuchiPhase() == 2 &&
              phaseBattle.fullIcons() == initialPhaseIcons - 1 &&
              phaseManager.instances[phaseBoss].stats.mp == initialPhaseMp - 20,
          "Phase Shift advances two moon ticks and consumes a regular action and SP");

    dsp::DemonManager manager(catalog);
    manager.limit = 2;
    const auto protagonist = manager.summon("Pixie", {});
    const auto ahriman = manager.summon("Ahriman", {});
    check(!protagonist.isEmpty() && !ahriman.isEmpty(), "boss transition fixture summons production profiles");
    manager.instances[protagonist].tactic = "manual";
    manager.instances[protagonist].stats.speed = 999;
    manager.instances[protagonist].stats.attack = 999;
    manager.instances[ahriman].stats.hp = ahrimanOpening->hp;
    manager.instances[ahriman].stats.mp = ahrimanOpening->mp;
    manager.instances[ahriman].tactic = "manual";
    dsp::TeamBattleController battle(manager, catalog, [](quint32) { return 0u; });
    check(battle.start({protagonist}, {ahriman}, &error, false, true) && battle.awaitingManual(),
          "a boss encounter starts in its opening phase");
    manager.instances[ahriman].stats.hp = 1;
    check(battle.step(dsp::CombatChoice{"physical", ahriman}).actor == protagonist,
          "opening-phase lethal hit resolves through the production battle controller");
    for (int frame = 0; frame < 12 && battle.busy(); ++frame) {
        manager.advance(2.0);
        battle.advance();
    }
    check(manager.instances[ahriman].stats.hp == ahrimanSecond->hp &&
              manager.instances[ahriman].maxHp(*catalog.find("Ahriman")) == ahrimanSecond->hp &&
              manager.instances[ahriman].maxMp(*catalog.find("Ahriman")) == ahrimanSecond->mp,
          "Ahriman transitions to phase two instead of being defeated at the first threshold");
    for (int action = 0; action < 3 && battle.awaitingManual() && battle.currentActor() == protagonist; ++action) {
        battle.step(dsp::CombatChoice{"pass", protagonist});
        for (int frame = 0; frame < 12 && battle.busy(); ++frame) {
            manager.advance(2.0);
            battle.advance();
        }
    }
    check(battle.currentActor() == ahriman && battle.manualMoves().contains("apocalypse") &&
              battle.manualMoves().contains("tentacle") && !battle.manualMoves().contains("agidyne") &&
              !battle.manualMoves().contains("hell's call"),
          "Ahriman's second body replaces its opening repertoire");

    dsp::DemonManager noahManager(catalog);
    noahManager.limit = 2;
    const auto mot = noahManager.summon("Mot", {});
    const auto noah = noahManager.summon("Noah", {});
    check(!mot.isEmpty() && !noah.isEmpty(), "Noah restriction fixture summons production profiles");
    noahManager.instances[mot].tactic = "manual";
    noahManager.instances[mot].stats.speed = 999;
    noahManager.instances[mot].stats.attack = 999;
    noahManager.instances[noah].stats.hp = noahOpening->hp;
    noahManager.instances[noah].stats.speed = 10;
    noahManager.instances[noah].tactic = "manual";
    quint32 noahRoll = 0;
    dsp::TeamBattleController noahBattle(noahManager, catalog, [&noahRoll](quint32 upper) {
        if (!upper) return 0u;
        return (++noahRoll % 2 == 1) ? 0u : upper - 1;
    });
    check(noahBattle.start({mot}, {noah}, &error, false, true) && noahBattle.awaitingManual(),
          "Noah encounter opens with the player acting");
    const auto openingMoves = noahBattle.manualMoves();
    check(openingMoves.contains("maragidyne") && !openingMoves.contains("mazandyne") &&
              !openingMoves.contains("domination"),
          "opening Noah element and boss-only phase-two actions are correctly gated");
    noahManager.instances[noah].stats.hp = 1;
    check(noahBattle.step(dsp::CombatChoice{"maragidyne", noah}).actor == mot,
          "the allowed opening element crosses Noah's phase threshold despite his physical reflection");
    for (int frame = 0; frame < 120 &&
         (noahBattle.busy() || (!noahBattle.awaitingManual() && noahBattle.result().isEmpty())); ++frame) {
        noahManager.advance(2.0);
        noahBattle.advance();
    }
    check(noahManager.instances[noah].stats.hp == noahSecond->hp,
          "Noah changes to the guide-backed second-phase vitals");
    check(noahBattle.awaitingManual() && noahBattle.currentActor() == noah,
          "Noah receives a manual boss action after the real phase transition");
    check(noahBattle.manualMoves().contains("domination") && noahBattle.manualMoves().contains("aurora") &&
              noahBattle.manualMoves().contains("maragidyne") && !noahBattle.manualMoves().contains("agidyne"),
          "Noah's second-phase Domination and Aurora actions are available after the real transition");

    dsp::DemonManager auroraManager(catalog);
    auroraManager.limit = 2;
    const auto auroraPlayer = auroraManager.summon("Atropos", {});
    const auto auroraBoss = auroraManager.summon("Noah", {});
    check(!auroraPlayer.isEmpty() && !auroraBoss.isEmpty(), "Aurora fixture summons production profiles");
    auroraManager.instances[auroraPlayer].stats.level = 99;
    auroraManager.instances[auroraBoss].stats.speed = 999;
    auroraManager.instances[auroraPlayer].tactic = "manual";
    auroraManager.instances[auroraBoss].tactic = "manual";
    dsp::TeamBattleController auroraBattle(auroraManager, catalog, [](quint32) { return 0u; });
    check(auroraBattle.start({auroraPlayer}, {auroraBoss}, &error, false, true) &&
              auroraBattle.step(dsp::CombatChoice{"aurora", auroraBoss}).skill == "aurora",
          "the production controller executes Aurora");
    for (int turn = 0; turn < 4 && auroraBattle.currentActor() == auroraBoss; ++turn) {
        for (int frame = 0; frame < 12 && auroraBattle.busy(); ++frame) {
            auroraManager.advance(2.0);
            auroraBattle.advance();
        }
        if (auroraBattle.currentActor() == auroraBoss)
            auroraBattle.step(dsp::CombatChoice{"pass", auroraBoss});
    }
    check(auroraBattle.currentActor() == auroraPlayer && auroraBattle.manualMoves().contains("bufudyne") &&
              !auroraBattle.manualMoves().contains("zandyne"),
          "Aurora advances the elemental window before the player's next turn");

    dsp::DemonManager kagutsuchiManager(catalog);
    kagutsuchiManager.limit = 2;
    const auto kagutsuchiPlayer = kagutsuchiManager.summon("Mot", {});
    const auto kagutsuchi = kagutsuchiManager.summon("Kagutsuchi", {});
    kagutsuchiManager.instances[kagutsuchiPlayer].stats.speed = 999;
    kagutsuchiManager.instances[kagutsuchiPlayer].stats.attack = 999;
    kagutsuchiManager.instances[kagutsuchiPlayer].tactic = "manual";
    kagutsuchiManager.instances[kagutsuchi].stats.speed = 10;
    kagutsuchiManager.instances[kagutsuchi].stats.hp = kagutsuchiOpening->hp;
    kagutsuchiManager.instances[kagutsuchi].tactic = "manual";
    quint32 kagutsuchiRoll = 0;
    dsp::TeamBattleController kagutsuchiBattle(kagutsuchiManager, catalog, [&kagutsuchiRoll](quint32 upper) {
        if (!upper) return 0u;
        return (++kagutsuchiRoll % 2 == 1) ? 0u : upper - 1;
    });
    check(kagutsuchiBattle.start({kagutsuchiPlayer}, {kagutsuchi}, &error, false, true) &&
              kagutsuchiBattle.awaitingManual(),
          "Kagutsuchi phase fixture starts through the production battle controller");
    kagutsuchiManager.instances[kagutsuchi].stats.hp = 1;
    kagutsuchiBattle.step(dsp::CombatChoice{"physical", kagutsuchi});
    for (int frame = 0; frame < 120 &&
         (kagutsuchiBattle.busy() || (!kagutsuchiBattle.awaitingManual() && kagutsuchiBattle.result().isEmpty())); ++frame) {
        kagutsuchiManager.advance(2.0);
        kagutsuchiBattle.advance();
    }
    check(kagutsuchiManager.instances[kagutsuchi].stats.hp == kagutsuchiSecond->hp,
          "Kagutsuchi changes to the guide-backed second-phase vitals");
    check(kagutsuchiBattle.currentActor() == kagutsuchi && kagutsuchiBattle.awaitingManual() &&
              kagutsuchiBattle.manualMoves().contains("dragon eye") &&
              kagutsuchiBattle.manualMoves().contains("infinite light") &&
              !kagutsuchiBattle.manualMoves().contains("phase shift"),
          "Dragon Eye and Infinite Light are gated until Kagutsuchi's real second phase");

    dsp::DemonManager eyeManager(catalog);
    eyeManager.limit = 2;
    const auto baal = eyeManager.summon("BaalAvatar", {});
    const auto eyeTarget = eyeManager.summon("Pixie", {});
    check(!baal.isEmpty() && !eyeTarget.isEmpty(), "Beast Eye fixture summons production profiles");
    eyeManager.instances[baal].tactic = "manual";
    eyeManager.instances[baal].stats.speed = 999;
    eyeManager.instances[eyeTarget].stats.hp = 100000;
    dsp::TeamBattleController eyeBattle(eyeManager, catalog, [](quint32) { return 0u; });
    check(eyeBattle.start({baal}, {eyeTarget}, &error, false, true) && eyeBattle.awaitingManual() &&
              eyeBattle.manualMoves().contains("beast eye"),
          "Beast Eye is a selectable action in the boss encounter");
    check(eyeBattle.step(dsp::CombatChoice{"physical", eyeTarget}).actor == baal,
          "the boss opens with a normal action before its second icon");
    for (int frame = 0; frame < 12 && eyeBattle.busy(); ++frame) {
        eyeManager.advance(2.0);
        eyeBattle.advance();
    }
    check(eyeBattle.awaitingManual() && eyeBattle.currentActor() == baal,
          "single-member boss receives a second ordinary Press Turn action");
    check(eyeBattle.step(dsp::CombatChoice{"beast eye", baal}).actor == baal,
          "Beast Eye resolves through the production battle controller");
    for (int frame = 0; frame < 12 && eyeBattle.busy(); ++frame) {
        eyeManager.advance(2.0);
        eyeBattle.advance();
    }
    check(eyeBattle.awaitingManual() && eyeBattle.currentActor() == baal,
          "Beast Eye adds half-turn icons that keep the boss turn active");

    dsp::DemonManager fliesManager(catalog);
    fliesManager.limit = 3;
    const auto flyTarget = fliesManager.summon("Pixie", {});
    const auto secondFlyTarget = fliesManager.summon("JackFrost", {});
    const auto fliesBoss = fliesManager.summon("Beelzebub", {});
    check(!flyTarget.isEmpty() && !secondFlyTarget.isEmpty() && !fliesBoss.isEmpty(),
          "Death Flies fixture summons source profiles");
    fliesManager.instances[flyTarget].stats.speed = 1;
    fliesManager.instances[fliesBoss].stats.speed = 999;
    fliesManager.instances[fliesBoss].tactic = "manual";
    dsp::TeamBattleController fliesBattle(fliesManager, catalog, [](quint32) { return 0u; });
    check(fliesBattle.start({flyTarget, secondFlyTarget}, {fliesBoss}, &error, false, true) &&
              fliesBattle.awaitingManual() && fliesBattle.currentActor() == fliesBoss &&
              fliesBattle.manualMoves().value("death flies").contains(flyTarget) &&
              fliesBattle.manualMoves().value("death flies").contains(secondFlyTarget) &&
              fliesBattle.manualMoves().contains("dekunda") && fliesBattle.manualMoves().contains("dekaja") &&
              fliesBattle.manualMoves().contains("focus") && fliesBattle.manualMoves().contains("mazanma") &&
              fliesBattle.manualMoves().contains("mazionga") && fliesBattle.manualMoves().contains("mazandyne") &&
              fliesBattle.manualMoves().contains("maziodyne") && fliesBattle.manualMoves().contains("megidolaon"),
          "boss Beelzebub receives the documented kit through the production battle action list");
    dsp::DemonManager compendiumManager(catalog);
    compendiumManager.limit = 2;
    const auto compendiumBeelzebub = compendiumManager.summon("Beelzebub", {});
    const auto compendiumTarget = compendiumManager.summon("Pixie", {});
    compendiumManager.instances[compendiumBeelzebub].stats.speed = 999;
    compendiumManager.instances[compendiumBeelzebub].tactic = "manual";
    dsp::TeamBattleController compendiumBattle(compendiumManager, catalog, [](quint32) { return 0u; });
    check(compendiumBattle.start({compendiumBeelzebub}, {compendiumTarget}, &error, false, false) &&
              compendiumBattle.awaitingManual() &&
              !compendiumBattle.manualMoves().contains("death flies"),
          "the reusable Beelzebub profile does not inherit its boss-only Death Flies action");

    dsp::DemonManager metatronManager(catalog);
    metatronManager.limit = 2;
    const auto metatronTarget = metatronManager.summon("Pixie", {});
    const auto metatron = metatronManager.summon("Metatron", {});
    metatronManager.instances[metatron].stats.speed = 999;
    metatronManager.instances[metatron].stats.level = 98;
    metatronManager.instances[metatron].tactic = "manual";
    dsp::TeamBattleController metatronBattle(metatronManager, catalog, [](quint32) { return 0u; });
    check(metatronBattle.start({metatronTarget}, {metatron}, &error, false, true) &&
              metatronBattle.awaitingManual() && metatronBattle.currentActor() == metatron &&
              metatronBattle.manualMoves().contains("dekunda") &&
              metatronBattle.manualMoves().contains("dekaja") &&
              metatronBattle.manualMoves().contains("fire of sinai") &&
              metatronBattle.manualMoves().contains("megidolaon") &&
              metatronBattle.manualMoves().contains("holy wrath"),
          "boss Metatron exposes guide-listed unique and shared actions in the production controller");

    dsp::DemonManager paleManager(catalog);
    paleManager.limit = 4;
    const auto paleTarget = paleManager.summon("Pixie", {});
    const auto paleRider = paleManager.summon("PaleRider", {});
    paleManager.instances[paleRider].stats.speed = 999;
    paleManager.instances[paleRider].tactic = "manual";
    dsp::TeamBattleController paleBattle(paleManager, catalog, [](quint32) { return 0u; });
    check(paleBattle.start({paleTarget}, {paleRider}, &error, false, true) &&
              paleBattle.awaitingManual() && paleBattle.currentActor() == paleRider &&
              paleBattle.manualMoves().contains("dragon eye") &&
              paleBattle.manualMoves().contains("call evil"),
          "Pale Rider's guide-listed Press Turn and Loa-summon actions are available to the boss");
    paleBattle.step(dsp::CombatChoice{"call evil", paleRider});
    for (int frame = 0; frame < 12 && paleBattle.busy(); ++frame) {
        paleManager.advance(2.0);
        paleBattle.advance();
    }
    int summonedLoa = 0;
    for (auto it = paleManager.instances.cbegin(); it != paleManager.instances.cend(); ++it)
        summonedLoa += it->species == "Loa";
    check(summonedLoa == 2, "Call Evil summons the configured Loa pair through production combat");

    dsp::DemonManager blackManager(catalog);
    blackManager.limit = 2;
    const auto blackTarget = blackManager.summon("Pixie", {});
    const auto blackFrost = blackManager.summon("BlackFrost", {});
    blackManager.instances[blackFrost].stats.speed = 999;
    blackManager.instances[blackFrost].tactic = "manual";
    dsp::TeamBattleController blackBattle(blackManager, catalog, [](quint32) { return 0u; });
    check(blackBattle.start({blackTarget}, {blackFrost}, &error, false, true) &&
              blackBattle.awaitingManual() && blackBattle.currentActor() == blackFrost &&
              blackBattle.manualMoves().contains("bufudyne"),
          "Black Frost boss receives the missing guide-listed Bufudyne without changing its summon profile");
    check(!catalog.find("BlackFrost")->skillDetails.contains("bufudyne"),
          "boss-only Bufudyne does not alter Black Frost's shared compendium profile");

    dsp::DemonManager thorFirstManager(catalog);
    thorFirstManager.limit = 2;
    const auto thorFirstTarget = thorFirstManager.summon("Pixie", {});
    const auto thorFirst = thorFirstManager.summon("Thor", {});
    thorFirstManager.instances[thorFirst].stats.level = 80;
    thorFirstManager.instances[thorFirst].stats.speed = 999;
    thorFirstManager.instances[thorFirst].tactic = "manual";
    dsp::TeamBattleController thorFirstBattle(thorFirstManager, catalog, [](quint32) { return 0u; });
    check(thorFirstBattle.start({thorFirstTarget}, {thorFirst}, &error, false, true, 0) &&
              thorFirstBattle.awaitingManual() && thorFirstBattle.currentActor() == thorFirst &&
              thorFirstBattle.manualMoves().contains("mazio") &&
              thorFirstBattle.manualMoves().contains("diarama") &&
              !thorFirstBattle.manualMoves().contains("dragon eye"),
          "Thor's first encounter exposes its early documented kit without later Dragon Eye");

    dsp::DemonManager thorSecondManager(catalog);
    thorSecondManager.limit = 2;
    const auto thorSecondTarget = thorSecondManager.summon("Pixie", {});
    const auto thorSecondId = thorSecondManager.summon("Thor", {});
    thorSecondManager.instances[thorSecondId].stats.level = 80;
    thorSecondManager.instances[thorSecondId].stats.speed = 999;
    thorSecondManager.instances[thorSecondId].tactic = "manual";
    dsp::TeamBattleController thorSecondBattle(thorSecondManager, catalog, [](quint32) { return 0u; });
    check(thorSecondBattle.start({thorSecondTarget}, {thorSecondId}, &error, false, true, 1) &&
              thorSecondBattle.awaitingManual() && thorSecondBattle.currentActor() == thorSecondId &&
              thorSecondBattle.manualMoves().contains("dragon eye") &&
              thorSecondBattle.manualMoves().contains("bolt storm") &&
              !thorSecondBattle.manualMoves().contains("mazio"),
          "Thor's later encounter exposes its guide-listed Dragon Eye kit, not first-appearance Mazio");

    dsp::DemonManager daisoujouManager(catalog);
    daisoujouManager.limit = 2;
    const auto daisoujouTarget = daisoujouManager.summon("Pixie", {});
    const auto daisoujou = daisoujouManager.summon("Daisoujou", {});
    daisoujouManager.instances[daisoujou].stats.speed = 999;
    daisoujouManager.instances[daisoujou].tactic = "manual";
    dsp::TeamBattleController daisoujouBattle(daisoujouManager, catalog, [](quint32) { return 0u; });
    check(daisoujouBattle.start({daisoujouTarget}, {daisoujou}, &error, false, true) &&
              daisoujouBattle.awaitingManual() && daisoujouBattle.currentActor() == daisoujou &&
              daisoujouBattle.manualMoves().contains("startle") &&
              daisoujouBattle.manualMoves().contains("meditation"),
          "Daisoujou's Startle joins Meditation in the production boss action list");

    dsp::DemonManager harlotManager(catalog);
    harlotManager.limit = 2;
    const auto harlotTarget = harlotManager.summon("Pixie", {});
    const auto motherHarlot = harlotManager.summon("MotherHarlot", {});
    harlotManager.instances[motherHarlot].stats.level = 74;
    harlotManager.instances[motherHarlot].stats.speed = 999;
    harlotManager.instances[motherHarlot].tactic = "manual";
    dsp::TeamBattleController harlotBattle(harlotManager, catalog, [](quint32) { return 0u; });
    check(harlotBattle.start({harlotTarget}, {motherHarlot}, &error, false, true) &&
              harlotBattle.awaitingManual() && harlotBattle.currentActor() == motherHarlot &&
              harlotBattle.manualMoves().contains("dragon eye") &&
              harlotBattle.manualMoves().contains("death lust") &&
              harlotBattle.manualMoves().contains("beast roar"),
          "Mother Harlot receives its missing Dragon Eye and existing boss moves");

    dsp::DemonManager forneusManager(catalog);
    forneusManager.limit = 2;
    const auto forneusTarget = forneusManager.summon("Pixie", {});
    const auto forneus = forneusManager.summon("Forneus", {});
    forneusManager.instances[forneus].stats.speed = 999;
    forneusManager.instances[forneus].tactic = "manual";
    dsp::TeamBattleController forneusBattle(forneusManager, catalog, [](quint32) { return 0u; });
    check(forneusBattle.start({forneusTarget}, {forneus}, &error, false, true) &&
              forneusBattle.awaitingManual() && forneusBattle.currentActor() == forneus &&
              forneusBattle.manualMoves().contains("bufu") &&
              forneusBattle.manualMoves().contains("mabufu"),
          "Forneus boss receives its two guide-listed ice spells");
    return 0;
}
