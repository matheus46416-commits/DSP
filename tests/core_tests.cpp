#include "WanderPolicy.h"
#include "Core.h"
#include "SimulationPolicies.h"
#include <QCoreApplication>
#include <QFile>
#include <QJsonDocument>
#include <QTemporaryDir>
#include <cstdlib>
#include <iostream>
using namespace dsp;
static int checks = 0;
static void check(bool v, const char *m) {
    ++checks;
    if (!v) {
        std::cerr << "FAIL: " << m << '\n';
        std::exit(1);
    }
}
int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    check(weightedChoiceIndex({1, 3}, 0) == 0 && weightedChoiceIndex({1, 3}, 1) == 1 &&
          weightedChoiceIndex({1, 3}, 3) == 1 && weightedChoiceIndex({1, 3}, 4) == 0 &&
          weightedChoiceIndex({0, -4, 2}, 0) == 2 && weightedChoiceIndex({0, -4, 0}, 8) == -1,
          "weighted AI choices respect relative weights and invalid entries");
    // Nominal body fits; tall body must land higher with room for both vitals.
    const QRect groundBounds(QPoint(0,0), QPoint(500,700));
    check(hudSafeGround(groundBounds, 1023, 280) == 710, "normal landing uses common anatomical floor");
    check(hudSafeGround(groundBounds, 1023, 360) == 630, "tall landing reserves vitals");
    check(hudSafeGround(groundBounds, 1023, -1) == 700, "unknown feet fallback");
    QString e;
    DemonCatalog c;
    check(c.load(QStringLiteral(JACKFROST_SOURCE_DIR) + "/catalog/legacy-test-fixture.json", &e), "catalog");
    check(c.find("jackfrost") && !c.find("JackFrost2D") && !c.find("Shadow") && c.json().size() == 124 && c.find("Snowman") && c.find("BlackFrost") && c.find("HollowKnight"), "lookup");
    for (const auto &id : QStringList{"Arsene", "Yakshini", "Nekomata",
                                      "Baal", "Ippon-Datara", "Dante", "Thanatos", "Loki",
                                      "Izanagi", "Demi-Fiend", "Kirby", "Ness", "Lucas",
                                      "PainElemental", "IceClimbers", "Isabelle", "Jigglypuff", "PacMan"})
        check(!c.find(id), "removed species");
    // Real battle controller, both encounter modes. Conditions must only
    // affect the selected side and never leak into a subsequent encounter.
    for(bool boss:{false,true}) {
        DemonManager itemsManager(c);
        const auto a=itemsManager.summon("JackFrost",QPoint(0,0),&e);
        const auto b=itemsManager.summon("BlackFrost",QPoint(300,0),&e);
        const auto ally=itemsManager.summon("Snowman",QPoint(600,0),&e);
        check(!a.isEmpty()&&!b.isEmpty()&&!ally.isEmpty(),"item battle participants");
        TeamBattleController encounter(itemsManager,c);
        check(encounter.start({a,ally},{b},&e,false,boss),"item encounter start");
        for(const auto &condition:QStringList{"charm","sleep","poison","shock","freeze","panic","mute","fear","burn","curse","berserk"}) {
            check(encounter.applyItemCondition(a,condition,"enemies",2)==QStringList{b},"enemy condition scope");
            check(encounter.status(b)==condition && encounter.status(a).isEmpty() && encounter.status(ally).isEmpty(),"enemy only");
            check(encounter.applyItemCondition(a,condition,"enemies",3)==QStringList{b},"repeat condition");
        }
        check(encounter.applyItemCondition(a,"sleep","self",2)==QStringList{a} && encounter.status(a)=="sleep" && encounter.status(ally).isEmpty(),"self curse");
        check(encounter.applyItemCondition(a,"poison","allies",3).size()==2 && encounter.status(ally)=="poison","allied curse");
        check(encounter.applyItemCondition(a,"shock","everyone",1).size()==3,"global condition");
        check(encounter.applyItemCondition(a,"invalid","everyone",1).isEmpty(),"reject unknown condition");
        encounter.cancel();
        check(encounter.applyItemCondition(a,"sleep","enemies",2).isEmpty(),"no effects outside battle");
    }
    const auto *minecraftZombie = c.find("MinecraftZombie");
    const auto *herobrine = c.find("Herobrine");
    const auto *pikachu = c.find("Pikachu");
    check(minecraftZombie && minecraftZombie->stats.hp == 148 &&
              minecraftZombie->id != c.find("Zombie")->id &&
              minecraftZombie->elementalRules["dark"] == "null", "Minecraft Zombie catalog");
    check(herobrine && herobrine->stats.magic == 38 &&
              herobrine->elementalRules["almighty"] == "drain" &&
              herobrine->skillDetails["white eyes"].toObject()["target"] == "enemies", "Herobrine catalog");
    check(pikachu && pikachu->animations.contains("walk"), "Pikachu walk sprites");
    // Exercise the production affinity path on both sides of Forneus's
    // Anti-Elec unlock: the innate electric weakness must remain until level 24.
    DemonCatalog affinityCatalog;
    check(affinityCatalog.load(QStringLiteral(JACKFROST_SOURCE_DIR) + "/catalog/demons.json", &e),
          "production affinity catalog load");
    const auto electricDamageAtLevel = [&](int level) {
        DemonManager affinityManager(affinityCatalog);
        const auto caster = affinityManager.summon("Thor", {}, &e);
        const auto target = affinityManager.summon("Forneus", {}, &e);
        affinityManager.instances[caster].stats.speed = 99;
        affinityManager.instances[caster].tactic = "manual";
        affinityManager.instances[target].stats.level = level;
        affinityManager.instances[target].stats.speed = 1;
        affinityManager.instances[target].tactic = "manual";
        TeamBattleController affinityBattle(affinityManager, affinityCatalog,
                                            [](quint32) { return 0u; });
        check(affinityBattle.start({caster}, {target}) &&
              affinityBattle.currentActor() == caster, "affinity unlock battle starts reproducibly");
        const int before = affinityManager.instances[target].stats.hp;
        check(affinityBattle.step(CombatChoice{"ziodyne", target}).actor == caster,
              "electric attack is accepted for affinity unlock test");
        for (int frame = 0; frame < 8 && affinityManager.instances[target].stats.hp == before; ++frame) {
            affinityManager.advance(1.2);
            affinityBattle.advance();
        }
        const int damage = before - affinityManager.instances[target].stats.hp;
        check(damage > 0, "electric affinity hit resolves");
        affinityBattle.cancel();
        return damage;
    };
    const int electricWeakDamage = electricDamageAtLevel(23);
    const int electricResistDamage = electricDamageAtLevel(24);
    check(electricWeakDamage > electricResistDamage && electricResistDamage > 0,
          "Anti-Elec changes real battle damage only after its unlock level");
    const auto sleepLandedAtLevel = [&](int level) {
        DemonManager affinityManager(affinityCatalog);
        const auto caster = affinityManager.summon("Apsaras", {}, &e);
        const auto target = affinityManager.summon("Aeros", {}, &e);
        affinityManager.instances[caster].stats.level = 12;
        affinityManager.instances[caster].stats.speed = 99;
        affinityManager.instances[caster].tactic = "manual";
        affinityManager.instances[target].stats.level = level;
        affinityManager.instances[target].stats.speed = 1;
        affinityManager.instances[target].tactic = "manual";
        TeamBattleController affinityBattle(affinityManager, affinityCatalog,
            [](quint32 bound) { return bound ? std::min<quint32>(20, bound - 1) : 0; });
        check(affinityBattle.start({caster}, {target}) &&
              affinityBattle.currentActor() == caster, "Anti-Mind status battle starts");
        check(affinityBattle.manualMoves().value("dormina").contains(target),
              "sleep target is legal before applying Anti-Mind");
        check(affinityBattle.step(CombatChoice{"dormina", target}).actor == caster,
              "sleep action is accepted for Anti-Mind integration");
        for (int frame = 0; frame < 8 && affinityBattle.status(target).isEmpty(); ++frame) {
            affinityManager.advance(1.2);
            affinityBattle.advance();
        }
        const bool landed = affinityBattle.status(target) == "sleep";
        affinityBattle.cancel();
        return landed;
    };
    check(sleepLandedAtLevel(13) && !sleepLandedAtLevel(14),
          "Anti-Mind reduces sleep application after its unlock in real status resolution");
    const auto *marine = c.find("DoomMarine");
    check(marine && marine->stats.hp == 900 && marine->stats.mp == 160 &&
              marine->skills.contains("bfg 9000") && marine->elementalRules["sleep"] == "null",
          "DoomMarine stats, skills and immunity");
    const auto &recoverySpecies = *c.find("JackFrost");
    DemonInstance recovering;
    recovering.stats = recoverySpecies.stats;
    recovering.stats.hp -= 25;
    recovering.stats.mp -= 10;
    check(!recovering.recoverOutsideBattle(29., false, recoverySpecies) &&
          !recovering.recoverOutsideBattle(1., true, recoverySpecies), "battle resets recovery timer");
    check(recovering.recoverOutsideBattle(30., false, recoverySpecies) &&
          recovering.stats.hp == recoverySpecies.stats.hp - 5 &&
          recovering.stats.mp == recoverySpecies.stats.mp, "recovery restores twenty up to caps");
    check(recovering.recoverOutsideBattle(30., false, recoverySpecies) &&
          !recovering.recoverOutsideBattle(30., false, recoverySpecies), "full resources do not trigger an effect");
    DemonSpecies sample;
    sample.stats = {78, 45, 6, 6, 7, 7, 9, 6};
    DemonInstance promoted;
    promoted.stats = sample.stats;
    promoted.stats.hp = 50;
    for (int i = 0; i < 10; ++i)
        check(promoted.gainLevel(sample), "level is granted");
    check(promoted.maxHp(sample) == 109 && promoted.maxMp(sample) == 59 &&
          promoted.stats.attack == 7 && promoted.stats.magic == 15 &&
          promoted.stats.defense == 7 && promoted.stats.speed == 8 &&
          promoted.stats.luck == 7 && promoted.stats.hp == 81, "one-point favored demon growth wheel");
    check(!promoted.gainLevel(sample), "ten-level cap");
    sample.stats = {744, 387, 32, 29, 35, 95, 34, 16};
    const auto capped = promoted.effectiveStats(sample);
    check(capped.level == 99 && capped.hp == 863 && capped.mp == 433, "level 99 limits effective bonuses");
    sample.stats.level = 89;
    const auto full = promoted.effectiveStats(sample);
    check(full.hp == 1042 && full.mp == 503 && full.attack == 33 && full.magic == 35 &&
          full.defense == 30 && full.speed == 40 && full.luck == 17,
          "ten demon levels grant ten capped stat points with favored growth");
    check(c.find("Pixie")->airborne && c.find("Cacodemon")->airborne &&
          c.find("Metatron")->airborne && !c.find("Sonic")->airborne &&
          !c.find("Slime")->airborne, "wander flight classification");
    check(WanderState::speedFor(1) < WanderState::speedFor(12) &&
          WanderState::speedFor(30) < WanderState::speedFor(99), "agility scales wander speed");
    for (const QString id : {"IronGolem", "Slime", "Sandman"}) {
        const auto *species = c.find(id);
        check(species && !species->airborne, "grounded regression fixture");
        WanderState drop;
        QRandomGenerator random(9);
        const QRect bounds(0, 0, 800, 500);
        const QPoint release(-30, 90);
        QPoint position = release;
        const auto step = [&](bool report, bool dragging = false) {
            const auto rule = wanderPolicy(bounds, position, species->airborne,
                                           true, dragging, report, true, true);
            if (rule.update)
                drop.advance(position, rule.bounds, species->airborne, rule.walk,
                             rule.blocked, 80, .02, random);
        };
        step(false, true);
        step(true);
        check(position == release, "drag and report still suspend falling");
        step(false);
        step(false);
        check(position.y() > release.y(), "manual drop falls despite hover or animation");
        for (int i = 0; i < 150; ++i)
            step(false);
        check(position == QPoint(release.x(), bounds.bottom()), "lands without shifting manual x");
        check(!wanderPolicy(bounds, release, true, true, false, false, false, true).update,
              "manually placed flying species stays airborne");
    }
    WanderState wander;
    QRandomGenerator wanderRng(17);
    QPoint petPosition(100, 20);
    const QRect petBounds(0, 0, 500, 400);
    for (int i = 0; i < 120; ++i)
        wander.advance(petPosition, petBounds, false, false, false, 80, .02, wanderRng);
    check(petPosition.y() == petBounds.bottom(), "ground pet lands even with wander disabled");
    const auto landed = petPosition;
    wander.advance(petPosition, petBounds, false, true, true, 80, .1, wanderRng);
    for (int i = 0; i < 19; ++i)
        wander.advance(petPosition, petBounds, false, true, false, 80, .1, wanderRng);
    check(petPosition == landed && wander.phase == WanderState::Paused &&
          wander.velocity.isNull(), "pause and two-second cooldown");
    wander.advance(petPosition, petBounds, false, true, false, 80, .2, wanderRng);
    check(wander.phase == WanderState::Resting, "wander resumes after cooldown");
    DemonManager petManager(c);
    const auto petId = petManager.summon("Pixie", {});
    petManager.instances[petId].wander = false;
    DemonManager petRestored(c);
    check(petRestored.restore(petManager.json()) && !petRestored.instances[petId].wander,
          "individual wander persists");
    DemonCatalog activeRoster;
    check(activeRoster.load(QStringLiteral(JACKFROST_SOURCE_DIR) + "/catalog/demons.json", &e),
          "active catalog for model verification");
    for (const auto &id : activeRoster.ids()) {
        const auto *species = activeRoster.find(id);
        check(species && !species->isStatic() && species->animations.contains("attack") &&
                  species->animations.contains("hurt") && species->animations.contains("victory"),
              "roster combat animations available");
        check(QFile::exists(QStringLiteral(JACKFROST_SOURCE_DIR) + "/" + species->model),
              "catalog model exists");
    }
    DemonManager staticManager(c);
    const QString staticId = staticManager.summon("Cerberus", {});
    check(!staticId.isEmpty() && staticManager.play(staticId, "attack"),
          "Cerberus plays attack");
    check(staticManager.play(staticId, "exorcise"), "roster species can be removed");
    staticManager.advance(1.7);
    check(staticManager.instances.isEmpty(), "static removal completes");
    check(!c.find("UnknownDemon"), "missing species");
    check(tokenize("summon \"Jack Frost\" 2").size() == 3, "quoted command");
    check(tokenize("ask 'hello world'")[1] == "hello world", "single quotes");
    check(tokenize(R"(open "C:\Users\João\Notas.txt")")[1] == R"(C:\Users\João\Notas.txt)",
          "Windows quoted paths");
    tokenize("ask \"open", &e);
    check(!e.isEmpty(), "invalid quote");
    DemonManager m(c);
    m.limit = 2;
    auto a = m.summon("JackFrost", {1, 2}), b = m.summon("JackFrost", {3, 4});
    check(!a.isEmpty() && a != b, "instance identifiers");
    check(m.summon("JackFrost", {}, &e).isEmpty(), "limit");
    check(!m.play("missing", "hurt", &e), "missing instance");
    check(!m.play(a, "missing", &e), "missing animation");
    check(m.play(a, "attack"), "attack");
    check(m.instances[b].animation.state() == "idle", "independent state");
    m.advance(1.3);
    check(m.instances[a].animation.state() == "idle", "return idle");
    AnimationController ac;
    check(!ac.play("attack", {"attack"}, true, 0), "invalid speed");
    ac.play("attack", {"attack"});
    check(!ac.play("hurt", {"hurt"}, false), "controlled interruption");
    ac.advance(-1);
    check(ac.time() == 0, "negative time");
    AnimationController lowHpIdle;
    check(lowHpIdle.play("idle_low_hp", {"idle_low_hp"}, true, 1., false, .5),
          "low-HP idle action accepted");
    lowHpIdle.advance(1.25);
    check(lowHpIdle.state() == "idle_low_hp" && lowHpIdle.time() < .5,
          "low-HP idle loops");
    AnimationController specialAttack;
    check(specialAttack.play("special_attack", {"special_attack"}),
          "special attack action accepted");
    AnimationController criticalHurt;
    check(criticalHurt.play("critical_hurt", {"critical_hurt"}),
          "critical hurt action accepted");
    DemonSpecies skillMapped;
    skillMapped.skillAnimations.insert("freikugel", "special_attack");
    check(skillMapped.json()["skillAnimations"].toObject()["freikugel"] == "special_attack",
          "per-skill animation mapping serialized");
    DemonManager restored(c);
    restored.limit = 2;
    check(restored.restore(m.json()), "restore");
    check(restored.instances[a].position == QPoint(1, 2), "restore position");
    auto bad = m.json();
    auto j = bad[0].toObject();
    j["id"] = "invalid-id";
    bad[0] = j;
    check(!restored.restore(bad, &e) && restored.instances.size() == 2, "transactional restore");
    QTemporaryDir dir;
    ConfigurationManager config(dir.path() + "/dsp.json");
    check(config.set("restore", true), "config bool");
    check(!config.set("limit", 0, &e), "config range");
    check(!config.set("limit", 9, &e), "hard cap config");
    check(!config.set("restore", "yes", &e), "config type");
    check(!config.set("demonInteractions", false) && !config.set("interactionCharacters", QJsonObject{}),
          "interaction disable settings are retired");
    check(config.save(), "save");
    ConfigurationManager read(dir.path() + "/dsp.json");
    check(read.load() && read.values["restore"].toBool(), "persistence");
    check(!read.values.contains("demonInteractions"), "retired interaction setting is not persisted");
    QFile corrupt(dir.path() + "/dsp.json");
    corrupt.open(QIODevice::WriteOnly);
    corrupt.write("invalid");
    corrupt.close();
    check(!read.load(&e), "corrupt config");
    QFile partial(dir.path() + "/partial.json");
    check(partial.open(QIODevice::WriteOnly), "open partial config");
    partial.write("{\"allowDesktopActions\":false,\"restore\":true}");
    partial.close();
    ConfigurationManager partialConfig(partial.fileName());
    check(partialConfig.load(&e) && partialConfig.values["restore"].toBool() &&
          !partialConfig.values["allowDesktopActions"].toBool() &&
          partialConfig.values["interactionLimit"].toInt() == 3,
          "partial config preserves defaults for omitted interactionLimit");
    check(!partialConfig.set("restore", "yes", &e) && e.contains("restore"),
          "invalid config type identifies key");
    ConfigurationManager migrated(dir.path() + "/legacy.json");
    QFile legacy(dir.path() + "/legacy.json");
    legacy.open(QIODevice::WriteOnly);
    legacy.write("{\"restore\":true,\"retiredSetting\":\"discard me\",\"creeperMinimize\":false,\"demonInteractions\":false,\"interactionLimit\":0}");
    legacy.close();
    check(migrated.load() && migrated.values["restore"].toBool(),
          "upgrade preserves recognized settings");
    check(!migrated.values.contains("demonInteractions") && !migrated.values["allowDesktopActions"].toBool() &&
          migrated.values["interactionLimit"].toInt() == 3, "legacy desktop preference and invalid limit do not disable interactions");
    check(!migrated.values.contains("retiredSetting"), "retired settings not retained");
    check(migrated.save(), "cleaned configuration saved");
    legacy.open(QIODevice::ReadOnly);
    check(!legacy.readAll().contains("retiredSetting"), "retired settings removed from disk");
    legacy.close();
    QRandomGenerator encounterRng(42);
    RandomEncounterSchedule encounter;
    check(encounter.nextAt() == 120000 && !encounter.takeDue(119999, encounterRng),
          "random encounters are enabled by default");
    constexpr qint64 interval = 2 * 60 * 1000LL;
    QRandomGenerator expectedRng(42);
    encounter.start(1000);
    check(encounter.nextAt() == 1000 + interval, "first roll is due after two minutes");
    for (int i = 0; i < 60; ++i) {
        const auto next = encounter.nextAt();
        check(!encounter.takeDue(next - 1, encounterRng), "does not roll early");
        check(encounter.takeDue(next, encounterRng) == (expectedRng.bounded(10) < 3),
              "three of ten outcomes triggers an encounter");
        check(encounter.nextAt() == next + interval, "reschedules after every roll");
    }
    const auto deferred = encounter.nextAt();
    check(!encounter.takeDue(deferred + 5000, encounterRng, true) &&
              encounter.nextAt() == deferred, "combat defers the pending roll");
    const auto resumed = deferred + 5000;
    check(encounter.takeDue(resumed, encounterRng) == (expectedRng.bounded(10) < 3) &&
              encounter.nextAt() == resumed + interval, "deferred roll runs after battle");
    PressTurnSystem turns;
    turns.begin(4);
    turns.consume(PressOutcome::Bonus);
    check(turns.full == 3 && turns.half == 1, "weakness or pass converts one icon");
    turns.consume(PressOutcome::Normal);
    turns.consume(PressOutcome::Penalty);
    check(turns.full == 1 && turns.half == 0, "normal and miss spend blinking icons first");
    turns.consume(PressOutcome::Pass);
    check(turns.full == 0 && turns.half == 1, "pass converts a full icon without a blinking icon");
    turns.consume(PressOutcome::Bonus);
    check(turns.empty(), "bonus still consumes the last half icon");
    turns.begin(3);
    turns.consume(PressOutcome::Bonus);
    turns.consume(PressOutcome::Pass);
    check(turns.full == 2 && turns.half == 0, "pass spends an existing blinking icon");
    turns.begin(4);
    turns.consume(PressOutcome::Penalty);
    check(turns.full == 2 && turns.half == 0, "null or drain spends two attacker icons");
    turns.consume(PressOutcome::EndPhase);
    check(turns.empty(), "reflection ends phase");
    for (int full = 0; full <= 4; ++full) {
        for (int half = 0; half <= 1 && full + half <= 4; ++half) {
            for (const auto outcome : {PressOutcome::Normal, PressOutcome::Pass,
                                       PressOutcome::Bonus, PressOutcome::Penalty,
                                       PressOutcome::EndPhase}) {
                PressTurnSystem table;
                table.full = full;
                table.half = half;
                int expectedFull = full, expectedHalf = half;
                if (outcome == PressOutcome::EndPhase) {
                    expectedFull = expectedHalf = 0;
                } else if ((outcome == PressOutcome::Bonus ||
                            (outcome == PressOutcome::Pass && expectedHalf == 0)) && expectedFull > 0) {
                    --expectedFull;
                    ++expectedHalf;
                } else {
                    const int spent = std::min(expectedHalf,
                        outcome == PressOutcome::Penalty ? 2 : 1);
                    expectedHalf -= spent;
                    expectedFull = std::max(0, expectedFull -
                        (outcome == PressOutcome::Penalty ? 2 : 1) + spent);
                }
                table.consume(outcome);
                check(table.full == expectedFull && table.half == expectedHalf &&
                      table.full >= 0 && table.half >= 0,
                      "Press Turn transition table keeps every valid icon state nonnegative");
            }
        }
    }
    TeamBattleController battle(m, c, [](quint32) { return 0u; });
    m.instances[a].stats.mp = 0;
    check(!battle.start({a}, {a}, &e), "self battle rejected");
    check(battle.start({a}, {b}, &e) && battle.currentActor() == a, "tie starts with team A");
    const int hpBefore = m.instances[b].stats.hp;
    check(battle.step().actor == a && m.instances[a].animation.state() == "attack" &&
              m.instances[b].stats.hp == hpBefore && battle.turn() == 0,
          "attack starts before HP and icons change");
    check(!battle.advance() && battle.step().actor.isEmpty(), "presentation blocks scheduling");
    m.advance(1.2);
    const auto impact = battle.advance();
    check(impact && impact->damage == hpBefore - m.instances[b].stats.hp &&
              m.instances[b].animation.state() == "hurt", "impact starts hurt after attack");
    check(impact && impact->indicator.contains("CRÍTICO") && battle.halfIcons() == 1,
          "a critical hit labels the target and preserves an attacker icon");
    m.advance(.65);
    battle.advance();
    battle.cancel();
    check(!battle.active() && battle.result() == "Interrompida" && battle.step().actor.isEmpty(),
          "cancel closes the resolved presentation and prevents another action");

    // Reproducible area-effect harness: battle rules resolve once, while HP
    // remains deferred until every independent presentation has finished.
    DemonManager areaManager(c);
    areaManager.limit = 3;
    const auto areaCaster = areaManager.summon("JackFrost", {});
    const auto areaOne = areaManager.summon("Zombieman", {});
    const auto areaTwo = areaManager.summon("Steve", {});
    check(!areaCaster.isEmpty() && !areaOne.isEmpty() && !areaTwo.isEmpty(), "area fixture summons");
    auto &casterUnit = areaManager.instances[areaCaster];
    casterUnit.stats.level = 20;
    casterUnit.stats.speed = 99;
    casterUnit.tactic = "manual";
    areaManager.instances[areaOne].stats.speed = 1;
    areaManager.instances[areaTwo].stats.speed = 1;
    TeamBattleController areaBattle(areaManager, c, [](quint32) { return 0u; });
    check(areaBattle.start({areaCaster}, {areaOne, areaTwo}, &e) && areaBattle.currentActor() == areaCaster,
          "manual area battle starts reproducibly");
    const auto legalMoves = areaBattle.manualMoves();
    check(legalMoves.value("mabufu").contains(areaOne) && legalMoves.value("mabufu").contains(areaTwo) &&
              !legalMoves.value("mabufu").contains(areaCaster), "area skill offers every opposing target only");
    const int areaHpOne = areaManager.instances[areaOne].stats.hp;
    const int areaHpTwo = areaManager.instances[areaTwo].stats.hp;
    const auto action = areaBattle.step(CombatChoice{"mabufu", areaOne});
    check(action.actor == areaCaster && action.target == areaOne, "manual area target accepted");
    QSet<QString> activeVisuals;
    for (int i = 0; i < 30 && activeVisuals.size() < 2; ++i) {
        areaManager.advance(.5);
        areaBattle.advance([&](const CombatImpact &impact) { activeVisuals.insert(impact.target); },
                           [&](const QString &id) { return activeVisuals.contains(id); });
    }
    check(activeVisuals == QSet<QString>{areaOne, areaTwo} &&
              areaManager.instances[areaOne].stats.hp == areaHpOne &&
              areaManager.instances[areaTwo].stats.hp == areaHpTwo,
          "all area effects start before deferred HP is committed");
    activeVisuals.remove(areaOne);
    check(!areaBattle.advance({}, [&](const QString &id) { return activeVisuals.contains(id); }) &&
              areaManager.instances[areaOne].stats.hp == areaHpOne &&
              areaManager.instances[areaTwo].stats.hp == areaHpTwo,
          "one unfinished area effect holds all impact feedback");
    areaBattle.cancel();
    check(areaBattle.result() == "Interrompida" && !areaBattle.active() &&
              (areaManager.instances[areaOne].stats.hp < areaHpOne ||
               areaManager.instances[areaTwo].stats.hp < areaHpTwo),
          "cancel commits already-resolved deferred area damage");

    QTemporaryDir passiveDir;
    QJsonArray passiveDefinitions;
    for (const auto &value : c.json()) {
        auto definition = value.toObject();
        if (!QSet<QString>{"JackFrost", "Zombieman", "Steve", "BlackFrost", "Dante"}
                 .contains(definition["id"].toString())) continue;
        definition["targetHeightPx"] = 100;
        if (definition["id"] == "JackFrost") {
            auto skills = definition["skills"].toArray();
            skills.append("attack all");
            skills.append("never yield");
            skills.append("counter");
            skills.append("drain attack");
            skills.append("me patra");
            skills.append("prayer");
            definition["skills"] = skills;
            auto details = definition["skillDetails"].toObject();
            details["attack all"] = QJsonObject{{"effect", "passive"}, {"cost", 0}};
            details["never yield"] = QJsonObject{{"effect", "passive"}, {"cost", 0}};
            details["counter"] = QJsonObject{{"effect", "passive"}, {"cost", 0}};
            details["drain attack"] = QJsonObject{{"effect", "passive"}, {"cost", 0}};
            details["me patra"] = QJsonObject{{"effect", "cleanse"}, {"target", "allies"},
                {"statuses", QJsonArray{"bind", "sleep", "panic"}}, {"cost", 12}};
            details["prayer"] = QJsonObject{{"effect", "heal"}, {"target", "allies"},
                {"heal", 1.0}, {"restoreMp", 1.0}, {"cleansesAll", true}, {"cost", 50}};
            definition["skillDetails"] = details;
        } else if (definition["id"] == "Steve") {
            auto skills = definition["skills"].toArray();
            skills.append("test sleep");
            skills.append("test poison");
            definition["skills"] = skills;
            auto details = definition["skillDetails"].toObject();
            details["test sleep"] = QJsonObject{{"effect", "status"}, {"target", "enemy"},
                {"status", "sleep"}, {"chance", 100}, {"baseAccuracy", 100}, {"cost", 0}};
            details["test poison"] = QJsonObject{{"effect", "status"}, {"target", "enemy"},
                {"status", "poison"}, {"chance", 100}, {"baseAccuracy", 100}, {"cost", 0}};
            definition["skillDetails"] = details;
        }
        passiveDefinitions.append(definition);
    }
    const auto passiveCatalogPath = passiveDir.filePath("passives.json");
    QFile passiveFile(passiveCatalogPath);
    check(passiveDir.isValid() && passiveFile.open(QIODevice::WriteOnly) &&
          passiveFile.write(QJsonDocument(passiveDefinitions).toJson()) > 0,
          "passive integration fixture write");
    passiveFile.close();
    DemonCatalog passiveCatalog;
    const bool passiveCatalogLoaded = passiveCatalog.load(passiveCatalogPath, &e);
    if (!passiveCatalogLoaded) std::cerr << "passive catalog diagnostic: " << qPrintable(e) << '\n';
    check(passiveCatalogLoaded, "passive integration catalog load");
    DemonManager attackAllManager(passiveCatalog);
    attackAllManager.limit = 3;
    const auto attackAllActor = attackAllManager.summon("JackFrost", {});
    const auto attackAllOne = attackAllManager.summon("Zombieman", {});
    const auto attackAllTwo = attackAllManager.summon("Steve", {});
    attackAllManager.instances[attackAllActor].stats.speed = 99;
    attackAllManager.instances[attackAllActor].stats.attack = 999;
    attackAllManager.instances[attackAllActor].stats.hp -= 10;
    const int attackAllActorHp = attackAllManager.instances[attackAllActor].stats.hp;
    attackAllManager.instances[attackAllActor].tactic = "manual";
    attackAllManager.instances[attackAllOne].stats.speed = 1;
    attackAllManager.instances[attackAllTwo].stats.speed = 1;
    TeamBattleController attackAllBattle(attackAllManager, passiveCatalog,
                                         [](quint32) { return 0u; });
    check(attackAllBattle.start({attackAllActor}, {attackAllOne, attackAllTwo}) &&
          attackAllBattle.currentActor() == attackAllActor &&
          attackAllBattle.manualMoves().value("physical").size() == 2,
          "Attack All exposes the physical action with every enemy as a target");
    const int attackAllHpOne = attackAllManager.instances[attackAllOne].stats.hp;
    const int attackAllHpTwo = attackAllManager.instances[attackAllTwo].stats.hp;
    check(attackAllBattle.step(CombatChoice{"physical", attackAllOne}).actor == attackAllActor,
          "Attack All accepts a basic attack action");
    attackAllManager.advance(1.2);
    attackAllBattle.advance();
    check(attackAllManager.instances[attackAllOne].stats.hp < attackAllHpOne &&
          attackAllManager.instances[attackAllTwo].stats.hp < attackAllHpTwo &&
          attackAllManager.instances[attackAllActor].stats.hp > attackAllActorHp,
          "Attack All damages both opponents and Drain Attack restores HP from basic physical hits");
    attackAllBattle.cancel();

    DemonManager cleanseManager(passiveCatalog);
    cleanseManager.limit = 4;
    const auto cleanseActor = cleanseManager.summon("JackFrost", {});
    const auto cleanseAlly = cleanseManager.summon("Zombieman", {});
    const auto cleanseFoe = cleanseManager.summon("Steve", {});
    cleanseManager.instances[cleanseActor].stats.speed = 1;
    cleanseManager.instances[cleanseActor].tactic = "manual";
    cleanseManager.instances[cleanseAlly].stats.speed = 1;
    cleanseManager.instances[cleanseFoe].stats.speed = 99;
    cleanseManager.instances[cleanseFoe].tactic = "manual";
    TeamBattleController cleanseBattle(cleanseManager, passiveCatalog,
                                       [](quint32) { return 99u; });
    check(cleanseBattle.start({cleanseActor, cleanseAlly}, {cleanseFoe}) &&
          cleanseBattle.currentActor() == cleanseFoe,
          "group cleanse integration battle starts with a status attacker");
    cleanseBattle.step(CombatChoice{"test sleep", cleanseAlly});
    for (int frame = 0; frame < 8 && cleanseBattle.currentActor() != cleanseActor; ++frame) {
        cleanseManager.advance(1.2);
        cleanseBattle.advance();
    }
    check(cleanseBattle.status(cleanseAlly) == "sleep" &&
          cleanseBattle.currentActor() == cleanseActor,
          "test status move creates sleep before the player cleanse action");
    check(cleanseBattle.step(CombatChoice{"me patra", cleanseActor}).actor == cleanseActor,
          "Me Patra group cleanse is accepted");
    for (int frame = 0; frame < 8 && !cleanseBattle.status(cleanseAlly).isEmpty(); ++frame) {
        cleanseManager.advance(1.2);
        cleanseBattle.advance();
    }
    check(cleanseBattle.status(cleanseAlly).isEmpty(),
          "Me Patra removes its documented ailment from every ally");
    cleanseBattle.cancel();

    DemonManager prayerManager(passiveCatalog);
    prayerManager.limit = 3;
    const auto prayerActor = prayerManager.summon("JackFrost", {});
    const auto prayerAlly = prayerManager.summon("Zombieman", {});
    const auto prayerFoe = prayerManager.summon("Steve", {});
    prayerManager.instances[prayerActor].stats.speed = 1;
    prayerManager.instances[prayerActor].stats.magic = 99;
    prayerManager.instances[prayerActor].stats.mp = 99;
    prayerManager.instances[prayerActor].tactic = "manual";
    prayerManager.instances[prayerAlly].stats.speed = 1;
    prayerManager.instances[prayerFoe].stats.speed = 99;
    prayerManager.instances[prayerFoe].tactic = "manual";
    const auto prayerMax = prayerManager.instances[prayerAlly].effectiveStats(*passiveCatalog.find("Zombieman"));
    prayerManager.instances[prayerAlly].stats.hp = 1;
    prayerManager.instances[prayerAlly].stats.mp = 0;
    TeamBattleController prayerBattle(prayerManager, passiveCatalog,
                                      [](quint32) { return 99u; });
    check(prayerBattle.start({prayerActor, prayerAlly}, {prayerFoe}) &&
          prayerBattle.currentActor() == prayerFoe,
          "Prayer integration battle starts with a status attacker");
    prayerBattle.step(CombatChoice{"test sleep", prayerAlly});
    for (int frame = 0; frame < 8 && prayerBattle.currentActor() != prayerActor; ++frame) {
        prayerManager.advance(1.2);
        prayerBattle.advance();
    }
    check(prayerBattle.status(prayerAlly) == "sleep" &&
          prayerBattle.currentActor() == prayerActor,
          "test status move creates poison before Prayer");
    check(prayerBattle.step(CombatChoice{"prayer", prayerActor}).actor == prayerActor,
          "Prayer full heal and cleanse is accepted");
    for (int frame = 0; frame < 8 && !prayerBattle.status(prayerAlly).isEmpty(); ++frame) {
        prayerManager.advance(1.2);
        prayerBattle.advance();
    }
    check(prayerManager.instances[prayerAlly].stats.hp == prayerMax.hp &&
          prayerManager.instances[prayerAlly].stats.mp == prayerMax.mp &&
          prayerBattle.status(prayerAlly).isEmpty(),
          "Prayer fully restores ally HP/MP and clears all ailments");
    prayerBattle.cancel();

    QTemporaryDir stingerDir;
    QJsonArray stingerDefinitions;
    for (const auto &id : {QStringLiteral("Dante"), QStringLiteral("Steve")}) {
        QFile source(QStringLiteral(JACKFROST_SOURCE_DIR) + "/catalog/characters/" + id + ".json");
        check(source.open(QIODevice::ReadOnly), "open modern Stinger battle definition");
        auto definition = QJsonDocument::fromJson(source.readAll()).object();
        definition["targetHeightPx"] = 100;
        definition["animationClips"] = QJsonObject{};
        definition["skillAnimations"] = QJsonObject{};
        if (id == "Dante") {
            auto skills = definition["skills"].toArray();
            for (qsizetype i = 0; i < skills.size(); ++i) {
                auto skill = skills[i].toObject();
                if (skill["name"] == "stinger") {
                    skill["unlockLevel"] = 1;
                    skills[i] = skill;
                }
            }
            definition["skills"] = skills;
        }
        stingerDefinitions.append(definition);
    }
    const auto stingerCatalogPath = stingerDir.filePath("catalog.json");
    QFile stingerCatalogFile(stingerCatalogPath);
    check(stingerDir.isValid() && stingerCatalogFile.open(QIODevice::WriteOnly) &&
          stingerCatalogFile.write(QJsonDocument(QJsonObject{
              {"maxLevel", 99}, {"demons", stingerDefinitions}}).toJson()) > 0,
          "write modern Stinger battle catalog");
    stingerCatalogFile.close();
    DemonCatalog stingerCatalog;
    check(stingerCatalog.load(stingerCatalogPath, &e), "load modern Stinger battle catalog");
    DemonManager stingerManager(stingerCatalog);
    const auto stingerDante = stingerManager.summon("Dante", {});
    const auto stingerTarget = stingerManager.summon("Steve", {});
    stingerManager.instances[stingerDante].stats.speed = 99;
    stingerManager.instances[stingerDante].stats.attack = 9999;
    stingerManager.instances[stingerDante].tactic = "manual";
    stingerManager.instances[stingerTarget].stats.speed = 1;
    stingerManager.instances[stingerTarget].tactic = "manual";
    const int stingerHp = stingerManager.instances[stingerDante].stats.hp;
    const int stingerTargetHp = stingerManager.instances[stingerTarget].stats.hp;
    TeamBattleController stingerBattle(stingerManager, stingerCatalog,
                                       [](quint32) { return 0u; });
    check(stingerBattle.start({stingerDante}, {stingerTarget}) && stingerBattle.active() &&
          stingerBattle.currentActor() == stingerDante &&
          stingerBattle.manualMoves().contains("stinger"),
          "Dante's documented Stinger is selectable in a real battle");
    stingerBattle.step(CombatChoice{"stinger", stingerTarget});
    stingerManager.advance(1.2);
    stingerBattle.advance();
    check(stingerManager.instances[stingerDante].stats.hp < stingerHp &&
          stingerManager.instances[stingerTarget].stats.hp < stingerTargetHp,
          "Stinger spends its HP cost and damages its selected target");
    stingerBattle.cancel();

    QTemporaryDir melodyDir;
    QJsonArray melodyDefinitions;
    for (const auto &id : {QStringLiteral("Trumpeter"), QStringLiteral("Steve")}) {
        QFile source(QStringLiteral(JACKFROST_SOURCE_DIR) + "/catalog/characters/" + id + ".json");
        check(source.open(QIODevice::ReadOnly), "open Trumpeter melody integration definition");
        auto definition = QJsonDocument::fromJson(source.readAll()).object();
        definition["targetHeightPx"] = 100;
        definition["animationClips"] = QJsonObject{};
        definition["skillAnimations"] = QJsonObject{};
        if (id == "Trumpeter") {
            auto skills = definition["skills"].toArray();
            for (qsizetype i = 0; i < skills.size(); ++i) {
                auto skill = skills[i].toObject();
                if (skill["name"] == "holy melody" || skill["name"] == "evil melody") {
                    skill["unlockLevel"] = 1;
                    skills[i] = skill;
                }
            }
            definition["skills"] = skills;
        }
        melodyDefinitions.append(definition);
    }
    const auto melodyCatalogPath = melodyDir.filePath("catalog.json");
    QFile melodyFile(melodyCatalogPath);
    check(melodyDir.isValid() && melodyFile.open(QIODevice::WriteOnly) &&
          melodyFile.write(QJsonDocument(QJsonObject{
              {"maxLevel", 99}, {"demons", melodyDefinitions}}).toJson()) > 0,
          "write modern melody battle catalog");
    melodyFile.close();
    DemonCatalog melodyCatalog;
    check(melodyCatalog.load(melodyCatalogPath, &e), "load modern melody battle catalog");
    DemonManager melodyManager(melodyCatalog);
    const auto melodyTrumpeter = melodyManager.summon("Trumpeter", {});
    const auto melodyTarget = melodyManager.summon("Steve", {});
    melodyManager.instances[melodyTrumpeter].stats.speed = 99;
    melodyManager.instances[melodyTrumpeter].tactic = "manual";
    melodyManager.instances[melodyTarget].stats.speed = 1;
    melodyManager.instances[melodyTarget].stats.hp = 1;
    TeamBattleController melodyBattle(melodyManager, melodyCatalog,
                                      [](quint32) { return 0u; });
    check(melodyBattle.start({melodyTrumpeter}, {melodyTarget}) &&
          melodyBattle.currentActor() == melodyTrumpeter &&
          melodyBattle.manualMoves().value("evil melody") == QStringList{melodyTarget},
          "Evil Melody automatically targets the non-caster with the lowest HP percentage");
    melodyBattle.step(CombatChoice{"evil melody", melodyTarget});
    for (int frame = 0; frame < 8 && melodyManager.instances.value(melodyTarget).stats.hp > 0; ++frame) {
        melodyManager.advance(1.2);
        melodyBattle.advance();
    }
    check(melodyManager.instances.value(melodyTarget).stats.hp == 0,
          "Evil Melody defeats its selected lowest-ratio target regardless of affinity");
    melodyBattle.cancel();
    DemonManager holyMelodyManager(melodyCatalog);
    const auto holyTrumpeter = holyMelodyManager.summon("Trumpeter", {});
    const auto holyTarget = holyMelodyManager.summon("Steve", {});
    holyMelodyManager.instances[holyTrumpeter].stats.speed = 99;
    holyMelodyManager.instances[holyTrumpeter].tactic = "manual";
    holyMelodyManager.instances[holyTarget].stats.speed = 1;
    const auto trumpeterMaximum = holyMelodyManager.instances[holyTrumpeter].effectiveStats(
        *melodyCatalog.find("Trumpeter"));
    const auto targetMaximum = holyMelodyManager.instances[holyTarget].effectiveStats(
        *melodyCatalog.find("Steve"));
    holyMelodyManager.instances[holyTrumpeter].stats.hp = 1;
    holyMelodyManager.instances[holyTrumpeter].stats.mp = 1;
    holyMelodyManager.instances[holyTarget].stats.hp = targetMaximum.hp;
    TeamBattleController holyMelodyBattle(holyMelodyManager, melodyCatalog,
                                          [](quint32) { return 0u; });
    check(holyMelodyBattle.start({holyTrumpeter}, {holyTarget}) &&
          holyMelodyBattle.currentActor() == holyTrumpeter &&
          holyMelodyBattle.manualMoves().value("holy melody") == QStringList{holyTrumpeter},
          "Holy Melody automatically selects the living combatant with the lowest HP percentage");
    holyMelodyBattle.step(CombatChoice{"holy melody", holyTrumpeter});
    for (int frame = 0; frame < 8 &&
         (holyMelodyManager.instances.value(holyTrumpeter).stats.hp < trumpeterMaximum.hp ||
          holyMelodyManager.instances.value(holyTrumpeter).stats.mp < trumpeterMaximum.mp); ++frame) {
        holyMelodyManager.advance(1.2);
        holyMelodyBattle.advance();
    }
    check(holyMelodyManager.instances.value(holyTrumpeter).stats.hp == trumpeterMaximum.hp &&
          holyMelodyManager.instances.value(holyTrumpeter).stats.mp == trumpeterMaximum.mp,
          "Holy Melody fully restores HP and MP of its selected lowest-ratio combatant");
    holyMelodyBattle.cancel();

    QTemporaryDir recarmdraDir;
    QJsonArray recarmdraDefinitions;
    for (const auto &id : {QStringLiteral("Lakshmi"), QStringLiteral("Steve")}) {
        QFile source(QStringLiteral(JACKFROST_SOURCE_DIR) + "/catalog/characters/" + id + ".json");
        check(source.open(QIODevice::ReadOnly), "open Recarmdra integration definition");
        auto definition = QJsonDocument::fromJson(source.readAll()).object();
        definition["targetHeightPx"] = 100;
        definition["animationClips"] = QJsonObject{};
        definition["skillAnimations"] = QJsonObject{};
        if (id == "Lakshmi") {
            auto skills = definition["skills"].toArray();
            for (qsizetype i = 0; i < skills.size(); ++i) {
                auto skill = skills[i].toObject();
                if (skill["name"] == "recarmdra") {
                    skill["unlockLevel"] = 1;
                    skills[i] = skill;
                }
            }
            definition["skills"] = skills;
        }
        recarmdraDefinitions.append(definition);
    }
    const auto recarmdraCatalogPath = recarmdraDir.filePath("catalog.json");
    QFile recarmdraFile(recarmdraCatalogPath);
    check(recarmdraDir.isValid() && recarmdraFile.open(QIODevice::WriteOnly) &&
          recarmdraFile.write(QJsonDocument(QJsonObject{
              {"maxLevel", 99}, {"demons", recarmdraDefinitions}}).toJson()) > 0,
          "write modern Recarmdra battle catalog");
    recarmdraFile.close();
    DemonCatalog recarmdraCatalog;
    check(recarmdraCatalog.load(recarmdraCatalogPath, &e), "load modern Recarmdra battle catalog");
    DemonManager recarmdraManager(recarmdraCatalog);
    const auto recarmdraCaster = recarmdraManager.summon("Lakshmi", {});
    const auto recarmdraAlly = recarmdraManager.summon("Steve", {});
    const auto recarmdraEnemy = recarmdraManager.summon("Steve", {});
    recarmdraManager.instances[recarmdraCaster].stats.speed = 99;
    recarmdraManager.instances[recarmdraCaster].tactic = "manual";
    recarmdraManager.instances[recarmdraAlly].tactic = "manual";
    recarmdraManager.instances[recarmdraEnemy].tactic = "manual";
    const auto casterMaximum = recarmdraManager.instances[recarmdraCaster].effectiveStats(
        *recarmdraCatalog.find("Lakshmi"));
    const auto allyMaximum = recarmdraManager.instances[recarmdraAlly].effectiveStats(
        *recarmdraCatalog.find("Steve"));
    recarmdraManager.instances[recarmdraCaster].stats.hp = 1;
    recarmdraManager.instances[recarmdraCaster].stats.mp = 0;
    recarmdraManager.instances[recarmdraAlly].stats.hp = 1;
    recarmdraManager.instances[recarmdraAlly].stats.mp = 0;
    TeamBattleController recarmdraBattle(recarmdraManager, recarmdraCatalog,
                                         [](quint32) { return 0u; });
    check(recarmdraBattle.start({recarmdraCaster, recarmdraAlly}, {recarmdraEnemy}) &&
          recarmdraBattle.currentActor() == recarmdraCaster &&
          recarmdraBattle.manualMoves().contains("recarmdra"),
          "Recarmdra is selectable when another ally can benefit from its sacrifice");
    recarmdraBattle.step(CombatChoice{"recarmdra", recarmdraCaster});
    for (int frame = 0; frame < 8 &&
         (recarmdraManager.instances.value(recarmdraAlly).stats.hp < allyMaximum.hp ||
          recarmdraManager.instances.value(recarmdraCaster).stats.hp > 0); ++frame) {
        recarmdraManager.advance(1.2);
        recarmdraBattle.advance();
    }
    check(recarmdraManager.instances.value(recarmdraCaster).stats.hp == 0 &&
          recarmdraManager.instances.value(recarmdraAlly).stats.hp == allyMaximum.hp &&
          recarmdraManager.instances.value(recarmdraAlly).stats.mp == allyMaximum.mp &&
          casterMaximum.hp > 1,
          "Recarmdra fully restores allied HP/MP and consumes its user");
    recarmdraBattle.cancel();

    QTemporaryDir thunderclapDir;
    QJsonArray thunderclapDefinitions;
    for (const auto &id : {QStringLiteral("Scathach"), QStringLiteral("Steve")}) {
        QFile source(QStringLiteral(JACKFROST_SOURCE_DIR) + "/catalog/characters/" + id + ".json");
        check(source.open(QIODevice::ReadOnly), "open Thunderclap integration definition");
        auto definition = QJsonDocument::fromJson(source.readAll()).object();
        definition["targetHeightPx"] = 100;
        definition["animationClips"] = QJsonObject{};
        definition["skillAnimations"] = QJsonObject{};
        if (id == "Scathach") {
            auto skills = definition["skills"].toArray();
            for (qsizetype i = 0; i < skills.size(); ++i) {
                auto skill = skills[i].toObject();
                if (skill["name"] == "thunderclap") {
                    skill["unlockLevel"] = 1;
                    skills[i] = skill;
                }
            }
            definition["skills"] = skills;
        } else {
            auto affinities = definition["affinities"].toObject();
            affinities["light"] = "normal";
            definition["affinities"] = affinities;
        }
        thunderclapDefinitions.append(definition);
    }
    const auto thunderclapCatalogPath = thunderclapDir.filePath("catalog.json");
    QFile thunderclapFile(thunderclapCatalogPath);
    check(thunderclapDir.isValid() && thunderclapFile.open(QIODevice::WriteOnly) &&
          thunderclapFile.write(QJsonDocument(QJsonObject{
              {"maxLevel", 99}, {"demons", thunderclapDefinitions}}).toJson()) > 0,
          "write modern Thunderclap battle catalog");
    thunderclapFile.close();
    DemonCatalog thunderclapCatalog;
    check(thunderclapCatalog.load(thunderclapCatalogPath, &e), "load modern Thunderclap battle catalog");
    DemonManager thunderclapManager(thunderclapCatalog);
    const auto thunderclapCaster = thunderclapManager.summon("Scathach", {});
    const auto thunderclapTarget = thunderclapManager.summon("Steve", {});
    thunderclapManager.instances[thunderclapCaster].stats.speed = 99;
    thunderclapManager.instances[thunderclapCaster].tactic = "manual";
    thunderclapManager.instances[thunderclapTarget].stats.speed = 1;
    thunderclapManager.instances[thunderclapTarget].tactic = "manual";
    const int thunderclapHp = thunderclapManager.instances[thunderclapTarget].stats.hp;
    const int thunderclapExpected = simulation::currentHpPercentageDamage(thunderclapHp, 50);
    TeamBattleController thunderclapBattle(thunderclapManager, thunderclapCatalog,
                                           [](quint32) { return 0u; });
    check(thunderclapBattle.start({thunderclapCaster}, {thunderclapTarget}) &&
          thunderclapBattle.currentActor() == thunderclapCaster &&
          thunderclapBattle.manualMoves().value("thunderclap") == QStringList{thunderclapTarget},
          "Thunderclap is selectable against a valid single target");
    thunderclapBattle.step(CombatChoice{"thunderclap", thunderclapTarget});
    for (int frame = 0; frame < 8 &&
         thunderclapManager.instances.value(thunderclapTarget).stats.hp == thunderclapHp; ++frame) {
        thunderclapManager.advance(1.2);
        thunderclapBattle.advance();
    }
    check(thunderclapManager.instances.value(thunderclapTarget).stats.hp == thunderclapHp - thunderclapExpected,
          "Thunderclap removes half the target's current HP in a real battle");
    thunderclapBattle.cancel();

    DemonManager endureManager(passiveCatalog);
    const auto endureUnit = endureManager.summon("JackFrost", {});
    const auto lethalAttacker = endureManager.summon("BlackFrost", {});
    const int lethalAttackerHp = endureManager.instances[lethalAttacker].stats.hp;
    endureManager.instances[endureUnit].stats.hp = 10;
    endureManager.instances[endureUnit].stats.speed = 1;
    endureManager.instances[endureUnit].tactic = "manual";
    endureManager.instances[lethalAttacker].stats.speed = 99;
    endureManager.instances[lethalAttacker].stats.attack = 999;
    endureManager.instances[lethalAttacker].tactic = "manual";
    TeamBattleController endureBattle(endureManager, passiveCatalog,
                                      [](quint32) { return 0u; });
    check(endureBattle.start({endureUnit}, {lethalAttacker}) &&
          endureBattle.currentActor() == lethalAttacker,
          "Never Yield lethal integration battle starts with the attacker");
    check(endureBattle.step(CombatChoice{"physical", endureUnit}).actor == lethalAttacker,
          "lethal physical attack is accepted");
    endureManager.advance(1.2);
    endureBattle.advance();
    check(endureManager.instances[endureUnit].stats.hp == 1 && endureBattle.active(),
          "Never Yield keeps a lethally hit unit at one HP in the real controller");
    check(endureManager.instances[lethalAttacker].stats.hp < lethalAttackerHp,
          "Counter retaliates against a physical hit at the source 50 percent threshold");
    endureBattle.cancel();

    QFile pierceSource(QStringLiteral(JACKFROST_SOURCE_DIR) + "/catalog/legacy-test-fixture.json");
    check(pierceSource.open(QIODevice::ReadOnly), "pierce fixture open");
    auto pierceDefinitions = QJsonDocument::fromJson(pierceSource.readAll()).array();
    for (qsizetype i = 0; i < pierceDefinitions.size(); ++i) {
        auto definition = pierceDefinitions[i].toObject();
        if (definition["id"] == "JackFrost") {
            auto skills = definition["skills"].toArray();
            skills.append("pierce");
            definition["skills"] = skills;
            auto details = definition["skillDetails"].toObject();
            details["pierce"] = QJsonObject{{"effect", "passive"}, {"cost", 0}};
            details["piercing shot"] = QJsonObject{{"effect", "damage"}, {"element", "almighty"},
                {"physicalPower", true}, {"power", 1.0}, {"cost", 0}, {"target", "enemy"}};
            definition["skillDetails"] = details;
            skills.append("piercing shot");
            definition["skills"] = skills;
        } else if (definition["id"] == "BlackFrost") {
            auto affinities = definition["elementalRules"].toObject();
            affinities["physical"] = "null";
            affinities["almighty"] = "null";
            definition["elementalRules"] = affinities;
        }
        pierceDefinitions[i] = definition;
    }
    QTemporaryDir pierceDir;
    QFile pierceFile(pierceDir.filePath("pierce.json"));
    check(pierceDir.isValid() && pierceFile.open(QIODevice::WriteOnly) &&
          pierceFile.write(QJsonDocument(pierceDefinitions).toJson()) > 0, "pierce fixture write");
    pierceFile.close();
    DemonCatalog pierceCatalog;
    check(pierceCatalog.load(pierceFile.fileName(), &e), "pierce catalog load");
    DemonManager pierceManager(pierceCatalog);
    const auto pierceActor = pierceManager.summon("JackFrost", {});
    const auto nulledTarget = pierceManager.summon("BlackFrost", {});
    pierceManager.instances[pierceActor].stats.speed = 99;
    pierceManager.instances[pierceActor].tactic = "manual";
    TeamBattleController pierceBattle(pierceManager, pierceCatalog, [](quint32) { return 0u; });
    check(pierceBattle.start({pierceActor}, {nulledTarget}) &&
          pierceBattle.manualMoves().contains("physical"), "Pierce battle starts");
    const int beforePierce = pierceManager.instances[nulledTarget].stats.hp;
    check(pierceBattle.step(CombatChoice{"physical", nulledTarget}).actor == pierceActor,
          "Pierce physical attack selected");
    pierceManager.advance(1.2);
    const auto pierced = pierceBattle.advance();
    check(pierced && pierced->damage > 0 && pierceManager.instances[nulledTarget].stats.hp < beforePierce,
          "Pierce bypasses null physical affinity");
    pierceBattle.cancel();
    DemonManager hybridManager(pierceCatalog);
    const auto hybridActor = hybridManager.summon("JackFrost", {});
    const auto hybridTarget = hybridManager.summon("BlackFrost", {});
    hybridManager.instances[hybridActor].stats.speed = 99;
    hybridManager.instances[hybridActor].tactic = "manual";
    TeamBattleController hybridBattle(hybridManager, pierceCatalog, [](quint32) { return 0u; });
    check(hybridBattle.start({hybridActor}, {hybridTarget}) &&
          hybridBattle.step(CombatChoice{"piercing shot", hybridTarget}).actor == hybridActor,
          "physical Almighty hybrid action selected");
    const int hybridTargetHp = hybridManager.instances[hybridTarget].stats.hp;
    hybridManager.advance(1.2);
    const auto hybridImpact = hybridBattle.advance();
    check(hybridImpact && hybridImpact->damage > 0 && hybridManager.instances[hybridTarget].stats.hp < hybridTargetHp,
          "Pierce applies to physical Almighty hybrid");
    hybridBattle.cancel();
    for (const auto &affinity : QStringList{"resist", "drain", "repel"}) {
        auto definitions = pierceDefinitions;
        for (qsizetype i = 0; i < definitions.size(); ++i) {
            auto definition = definitions[i].toObject();
            if (definition["id"] == "BlackFrost") {
                auto rules = definition["elementalRules"].toObject();
                rules["physical"] = affinity;
                definition["elementalRules"] = rules;
                definitions[i] = definition;
                break;
            }
        }
        QFile scenarioFile(pierceDir.filePath(affinity + ".json"));
        check(scenarioFile.open(QIODevice::WriteOnly) &&
              scenarioFile.write(QJsonDocument(definitions).toJson()) > 0, "Pierce affinity fixture write");
        scenarioFile.close();
        check(pierceCatalog.load(scenarioFile.fileName(), &e), "Pierce affinity catalog reload");
        DemonManager scenarioManager(pierceCatalog);
        const auto source = scenarioManager.summon("JackFrost", {});
        const auto destination = scenarioManager.summon("BlackFrost", {});
        scenarioManager.instances[source].stats.speed = 99;
        scenarioManager.instances[source].tactic = "manual";
        TeamBattleController scenarioBattle(scenarioManager, pierceCatalog, [](quint32) { return 0u; });
        check(scenarioBattle.start({source}, {destination}) &&
              scenarioBattle.step(CombatChoice{"physical", destination}).actor == source,
              "Pierce affinity battle starts");
        const int targetHp = scenarioManager.instances[destination].stats.hp;
        const int sourceHp = scenarioManager.instances[source].stats.hp;
        scenarioManager.advance(1.2);
        const auto impact = scenarioBattle.advance();
        if (affinity == "repel")
            check(impact && scenarioManager.instances[source].stats.hp < sourceHp &&
                  scenarioManager.instances[destination].stats.hp == targetHp,
                  "Pierce preserves Repel");
        else
            check(impact && scenarioManager.instances[destination].stats.hp < targetHp,
                  affinity == "drain" ? "Pierce bypasses Drain" : "Pierce bypasses Resist");
        scenarioBattle.cancel();
    }
    for (const auto &affinity : QStringList{"null", "drain"}) {
        auto definitions = pierceDefinitions;
        for (qsizetype i = 0; i < definitions.size(); ++i) {
            auto definition = definitions[i].toObject();
            if (definition["id"] == "BlackFrost") {
                auto rules = definition["elementalRules"].toObject();
                rules["physical"] = affinity;
                definition["elementalRules"] = rules;
                definitions[i] = definition;
                break;
            }
        }
        const QString fileName = pierceDir.filePath("ordinary-" + affinity + ".json");
        QFile scenarioFile(fileName);
        check(scenarioFile.open(QIODevice::WriteOnly) &&
              scenarioFile.write(QJsonDocument(definitions).toJson()) > 0,
              "non-Pierce affinity fixture write");
        scenarioFile.close();
        check(pierceCatalog.load(fileName, &e), "non-Pierce affinity catalog reload");
        DemonManager scenarioManager(pierceCatalog);
        const auto source = scenarioManager.summon("Zombieman", {});
        const auto destination = scenarioManager.summon("BlackFrost", {});
        scenarioManager.instances[source].stats.speed = 99;
        scenarioManager.instances[source].tactic = "manual";
        if (affinity == "drain") scenarioManager.instances[destination].stats.hp -= 30;
        TeamBattleController scenarioBattle(scenarioManager, pierceCatalog, [](quint32) { return 0u; });
        check(scenarioBattle.start({source}, {destination}) &&
              scenarioBattle.step(CombatChoice{"physical", destination}).actor == source,
              "non-Pierce affinity attack starts");
        const int targetBefore = scenarioManager.instances[destination].stats.hp;
        scenarioManager.advance(1.2);
        const auto impact = scenarioBattle.advance();
        if (affinity == "null")
            check(impact && impact->indicator == "NULO" && impact->damage == 0 &&
                  scenarioManager.instances[destination].stats.hp == targetBefore &&
                  scenarioBattle.fullIcons() == 0 && scenarioBattle.halfIcons() == 0,
                  "Null blocks ordinary physical damage and spends two Press Turns");
        else
            check(impact && impact->indicator == "GOLPE ABSORVIDO" &&
                  scenarioManager.instances[destination].stats.hp > targetBefore &&
                  scenarioBattle.fullIcons() == 0 && scenarioBattle.halfIcons() == 0,
                  "Drain absorbs ordinary physical damage and spends two Press Turns");
        scenarioBattle.cancel();
    }

    DemonManager chargedTest(c);
    const auto chargedId = chargedTest.summon("Creeper", {});
    auto &charged = chargedTest.instances[chargedId];
    const auto &creeper = *c.find("Creeper");
    const auto ordinary = charged.stats;
    check(charged.chargeFromLightning(creeper) && !charged.chargeFromLightning(creeper),
          "lightning charges an instance only once");
    check(charged.stats.hp == ordinary.hp * 2 && charged.stats.mp == ordinary.mp * 2 &&
              charged.stats.attack == ordinary.attack * 2 && charged.stats.speed == ordinary.speed * 2 &&
              charged.json()["chargedCreeper"].toBool(),
          "charge doubles effective stats and is saved");
    const auto normalId = chargedTest.summon("Creeper", {});
    check(!chargedTest.instances[normalId].chargedCreeper, "new Creepers start uncharged");

    DemonManager lightningBattle(c);
    const auto thor = lightningBattle.summon("Thor", {});
    const auto targetCreeper = lightningBattle.summon("Creeper", {});
    const auto thorAlly = lightningBattle.summon("JackFrost", {});
    const auto secondThorAlly = lightningBattle.summon("JackFrost", {});
    auto &casterThor = lightningBattle.instances[thor];
    auto &receiverCreeper = lightningBattle.instances[targetCreeper];
    casterThor.stats.speed = 99;
    casterThor.tactic = "manual";
    receiverCreeper.stats.hp = 10;
    const int expectedHealing = qRound(4. * casterThor.stats.magic * 1.45 - receiverCreeper.stats.magic);
    TeamBattleController lightning(lightningBattle, c, [](quint32) { return 0u; });
    check(lightning.start({thor, thorAlly, secondThorAlly}, {targetCreeper}), "start lightning battle");
    lightning.step(CombatChoice{"zionga", targetCreeper});
    QString electricIndicator;
    for (int i = 0; i < 30 && electricIndicator.isEmpty(); ++i) {
        lightningBattle.advance(.1);
        const auto event = lightning.advance();
        if (event && event->target == targetCreeper)
            electricIndicator = event->indicator;
    }
    check(electricIndicator == "GOLPE ABSORVIDO", "absorption shows its label on the target");
    check(receiverCreeper.chargedCreeper && receiverCreeper.stats.hp == 20 + expectedHealing &&
          receiverCreeper.stats.attack == ordinary.attack * 2 &&
          receiverCreeper.stats.defense == ordinary.defense * 2,
          "Zionga heals the calculated hit and immediately charges the Creeper");
    check(lightning.activeTeam() == 0 && lightning.fullIcons() == 1 && lightning.halfIcons() == 0,
          "absorbed lightning spends exactly two attacker icons and does not end their phase");
    lightning.cancel();
    check(receiverCreeper.chargedCreeper && receiverCreeper.json()["chargedCreeper"].toBool(),
          "the charge persists after leaving combat and in the save data");

    DemonManager snowBattle(c);
    const auto snow = snowBattle.summon("Snowman", {});
    const auto frostTarget = snowBattle.summon("Cerberus", {});
    check(snowBattle.play(snow, "dance"), "Snowman has imported desktop gestures");
    snowBattle.instances[snow].stats.speed = 99;
    snowBattle.instances[snow].tactic = "manual";
    TeamBattleController winter(snowBattle, c, [](quint32) { return 0u; });
    check(winter.start({snow}, {frostTarget}, nullptr, true) &&
              snowBattle.instances[snow].animation.state() == "idle",
          "battle preempts snowman gestures");
    check(winter.manualMoves().value("bufu").contains(frostTarget), "Snowman can cast Bufu");
    winter.step(CombatChoice{"bufu", frostTarget});
    snowBattle.advance(1.2);
    const auto warded = winter.advance();
    check(warded && warded->damage > 0 && winter.halfIcons() == 1 &&
              winter.hasSnowWard(0) && !winter.hasSnowWard(1),
          "snow ward protects only the team with the Snowman");
    winter.cancel();

    QFile baseline(QStringLiteral(JACKFROST_SOURCE_DIR) + "/catalog/legacy-test-fixture.json");
    check(baseline.open(QIODevice::ReadOnly), "open catalog for mixed affinity fixture");
    auto fixture = QJsonDocument::fromJson(baseline.readAll()).array();
    for (qsizetype i = 0; i < fixture.size(); ++i) {
        auto demon = fixture[i].toObject();
        if (demon["id"] == "Thor")
            demon["skills"] = QJsonArray{"mazio"};
        if (demon["id"] == "Pinky") {
            auto stats = demon["stats"].toObject();
            stats["agility"] = 19;
            stats["hp"] = 670;
            demon["stats"] = stats;
        }
        fixture[i] = demon;
    }
    QFile fixtureFile(dir.filePath("mixed-affinity.json"));
    check(fixtureFile.open(QIODevice::WriteOnly), "write fixture");
    fixtureFile.write(QJsonDocument(fixture).toJson());
    fixtureFile.close();
    DemonCatalog mixedCatalog;
    check(mixedCatalog.load(fixtureFile.fileName()), "mixed catalog");
    DemonManager mixed(mixedCatalog);
    const auto caster = mixed.summon("Thor", {});
    const auto ally = mixed.summon("JackFrost", {});
    const auto weak = mixed.summon("Pinky", {});
    const auto repel = mixed.summon("Thor", {});
    mixed.instances[caster].stats.speed = 40;
    mixed.instances[ally].stats.speed = 40;
    TeamBattleController area(mixed, mixedCatalog, [](quint32) { return 0u; });
    check(area.start({caster, ally}, {weak, repel}) && area.fullIcons() == 2,
          "two initial icons for two living members");
    check(area.step().actor == caster && mixed.instances[caster].stats.mp == 3000,
          "area cost waits for cast presentation");
    mixed.advance(1.25);
    const auto firstHit = area.advance();
    check(firstHit && area.fullIcons() == 0 && area.halfIcons() == 0 &&
              mixed.instances[caster].stats.mp == 2992 &&
              mixed.instances[caster].stats.hp < 2000 && mixed.instances[weak].stats.hp < 670 &&
              mixed.instances[repel].stats.hp == 2000,
          "reflection overrides weakness and spends the full phase");
    int events = 1;
    for (int i = 0; i < 8 && area.busy(); ++i) {
        mixed.advance(1.7);
        events += area.advance().has_value();
    }
    check(events == 3 && area.currentActor() == weak && area.fullIcons() == 2,
          "target and reflected impacts presented before the opposing phase");
    DemonManager arena(c);
    const auto summon = [&](QStringList names) {
        QStringList ids;
        for (const auto &name : names)
            ids << arena.summon(name, {});
        return ids;
    };
    const auto teamA = summon({"JackFrost", "Slime", "Thor", "Pixie"});
    const auto teamB = summon({"Cerberus", "DoomMarine", "HellBiker", "Cyberdemon"});
    QMap<QString, int> initialLevels;
    for (const auto &id : teamA + teamB) initialLevels[id] = arena.instances[id].stats.level;
    TeamBattleController duel(arena, c, [](quint32) { return 0u; });
    check(arena.instances[teamA[0]].stats.magic == 9 &&
              arena.instances[teamA[2]].stats.hp == 2000, "specified catalog stats");
    arena.instances[teamB[1]].stats.speed = 80;
    arena.instances[teamA[3]].stats.speed = 35;
    check(duel.start(teamA, teamB) && duel.currentActor() == teamB[1] && duel.fullIcons() == 4,
          "4v4 initiates by team sum then member agility");
    check(duel.opponent(teamB[1]) == teamA[3] && duel.opponent("unknown").isEmpty(),
          "opponent comes from the opposing team");
    arena.instances[teamB[1]].tactic = "manual";
    check(duel.awaitingManual() && duel.step().actor.isEmpty(), "manual fighter waits for input");
    check(duel.manualMoves().value("physical").contains(teamA[3]) &&
              duel.step(CombatChoice{"physical", teamB[1]}).actor.isEmpty(),
          "manual basic attack lists enemies and rejects friendly targets");
    arena.instances[teamB[1]].tactic.clear();
    int actions = 0;
    for (int i = 0; i < 2400 && (duel.active() || duel.busy()); ++i) {
        if (duel.active() && !duel.busy())
            actions += !duel.step().actor.isEmpty();
        arena.advance(2.5);
        duel.advance();
    }
    check(actions > 4 && !duel.active() && !duel.result().isEmpty(),
          "seeded CPU 4v4 completes");
    check(arena.instances.size() < 8, "defeated units leave the desktop");
    for (const auto &unit : arena.instances) {
        const bool fromA = teamA.contains(unit.id);
        const auto &opponents = fromA ? teamB : teamA;
        int defeatedLevelSum = 0;
        for (const auto &id : opponents) defeatedLevelSum += initialLevels.value(id);
        const int expectedBattleXp = defeatedLevelSum * 100 / opponents.size();
        const auto *definition = c.find(unit.species);
        check(definition != nullptr, "rewarded unit species exists");
        int expectedLevel = definition->stats.level;
        int expectedRemainder = expectedBattleXp;
        while (expectedLevel < 99 && expectedRemainder >= std::max(100, expectedLevel * 100)) {
            expectedRemainder -= std::max(100, expectedLevel * 100);
            ++expectedLevel;
        }
        check(unit.stats.level == expectedLevel && unit.experience == expectedRemainder,
              "battle reward follows defeated level curve without direct level grant");
    }
    DemonManager bossRewardManager(c);
    const auto bossRewardActor = bossRewardManager.summon("JackFrost", {});
    const auto bossRewardEnemy = bossRewardManager.summon("BlackFrost", {});
    bossRewardManager.instances[bossRewardActor].stats.speed = 99;
    bossRewardManager.instances[bossRewardActor].stats.attack = 99;
    bossRewardManager.instances[bossRewardActor].tactic = "manual";
    bossRewardManager.instances[bossRewardEnemy].stats.speed = 1;
    bossRewardManager.instances[bossRewardEnemy].stats.hp = 1;
    const int bossRewardLevel = bossRewardManager.instances[bossRewardEnemy].stats.level;
    TeamBattleController bossRewardBattle(bossRewardManager, c, [](quint32) { return 0u; });
    check(bossRewardBattle.start({bossRewardActor}, {bossRewardEnemy}, &e, false, true),
          "boss XP fixture starts");
    check(bossRewardBattle.step(CombatChoice{"physical", bossRewardEnemy}).actor == bossRewardActor,
          "boss XP attack selected");
    for (int i = 0; i < 30 && (bossRewardBattle.active() || bossRewardBattle.busy()); ++i) {
        bossRewardManager.advance(2.5);
        bossRewardBattle.advance();
    }
    int expectedBossLevel = c.find("JackFrost")->stats.level;
    int expectedBossXp = simulation::battleExperienceReward(
        bossRewardLevel, 1, bossRewardManager.instances[bossRewardActor].stats.level, true);
    const int bossGainLimit = c.find("JackFrost")->gainLimit();
    int bossGains = 0;
    while (expectedBossLevel < 99 && bossGains < bossGainLimit &&
           expectedBossXp >= simulation::experienceRequiredForNextLevel(
               expectedBossLevel, c.find("JackFrost")->stats.level, false)) {
        expectedBossXp -= simulation::experienceRequiredForNextLevel(
            expectedBossLevel, c.find("JackFrost")->stats.level, false);
        ++expectedBossLevel;
        ++bossGains;
    }
    if (bossGains >= bossGainLimit) expectedBossXp = 0;
    check(!bossRewardBattle.active() &&
          bossRewardManager.instances[bossRewardActor].stats.level == expectedBossLevel &&
          bossRewardManager.instances[bossRewardActor].experience == expectedBossXp,
          "boss reward follows the same documented level-scaling policy");
    DemonCatalog levelAdjustedCatalog;
    check(levelAdjustedCatalog.load(QStringLiteral(JACKFROST_SOURCE_DIR) + "/catalog/demons.json", &e),
          "level-difference XP catalog loads");
    DemonManager levelAdjustedManager(levelAdjustedCatalog);
    levelAdjustedManager.limit = 8;
    const auto levelAdjustedJack = levelAdjustedManager.summon("JackFrost", {});
    const auto levelAdjustedHero = levelAdjustedManager.summon("DemiFiend", {});
    const auto levelAdjustedEnemy = levelAdjustedManager.summon("BlackFrost", {});
    const auto reserve = levelAdjustedManager.summon("Pixie", {});
    const auto watchfulReserve = levelAdjustedManager.summon("KoppaTengu", {});
    const auto defeatedWatchfulReserve = levelAdjustedManager.summon("KoppaTengu", {});
    const auto enemyOwnedReserve = levelAdjustedManager.summon("KoppaTengu", {});
    const auto *watchfulDefinition = levelAdjustedCatalog.find("KoppaTengu");
    for (const auto &watchfulId : {watchfulReserve, defeatedWatchfulReserve, enemyOwnedReserve}) {
        auto &unit = levelAdjustedManager.instances[watchfulId];
        unit.levelsGained = std::max(0, 20 - watchfulDefinition->stats.level);
        unit.recalculate(*watchfulDefinition);
    }
    levelAdjustedManager.instances[defeatedWatchfulReserve].stats.hp = 0;
    levelAdjustedManager.instances[enemyOwnedReserve].playerOwned = false;
    levelAdjustedManager.instances[levelAdjustedJack].stats.speed = 99;
    levelAdjustedManager.instances[levelAdjustedJack].stats.attack = 99;
    levelAdjustedManager.instances[levelAdjustedJack].tactic = "manual";
    auto &hero = levelAdjustedManager.instances[levelAdjustedHero];
    const auto *heroDefinition = levelAdjustedCatalog.find("DemiFiend");
    check(heroDefinition && heroDefinition->stats.level <= 50, "Demi-Fiend progression definition");
    hero.levelsGained = 50 - heroDefinition->stats.level;
    hero.recalculate(*heroDefinition);
    levelAdjustedManager.instances[levelAdjustedHero].stats.speed = 1;
    levelAdjustedManager.instances[levelAdjustedEnemy].stats.speed = 1;
    levelAdjustedManager.instances[levelAdjustedEnemy].stats.hp = 1;
    const int levelAdjustedEnemyLevel = levelAdjustedManager.instances.value(levelAdjustedEnemy).stats.level;
    const int heroStartLevel = levelAdjustedManager.instances.value(levelAdjustedHero).stats.level;
    const int reserveStartXp = levelAdjustedManager.instances.value(reserve).experience;
    const auto initialWatchfulReserve = levelAdjustedManager.instances.value(watchfulReserve);
    const int defeatedReserveStartXp = levelAdjustedManager.instances.value(defeatedWatchfulReserve).experience;
    const int enemyReserveStartXp = levelAdjustedManager.instances.value(enemyOwnedReserve).experience;
    const auto initialAdjustedJack = levelAdjustedManager.instances.value(levelAdjustedJack);
    const auto initialAdjustedHero = levelAdjustedManager.instances.value(levelAdjustedHero);
    TeamBattleController levelAdjustedBattle(levelAdjustedManager, levelAdjustedCatalog, [](quint32) { return 0u; });
    check(levelAdjustedBattle.start({levelAdjustedJack, levelAdjustedHero}, {levelAdjustedEnemy}, &e) &&
              levelAdjustedBattle.currentActor() == levelAdjustedJack,
          "level-difference XP encounter starts with reproducible actor");
    check(levelAdjustedBattle.step(CombatChoice{"physical", levelAdjustedEnemy}).actor == levelAdjustedJack,
          "level-difference XP defeat is selected manually");
    for (int i = 0; i < 30 && (levelAdjustedBattle.active() || levelAdjustedBattle.busy()); ++i) {
        levelAdjustedManager.advance(2.5);
        levelAdjustedBattle.advance();
    }
    const int expectedAdjustedXp = simulation::battleExperienceReward(
        levelAdjustedEnemyLevel, 1, heroStartLevel, false);
    auto expectedJackState = initialAdjustedJack;
    auto expectedHeroState = initialAdjustedHero;
    auto expectedWatchfulState = initialWatchfulReserve;
    expectedJackState.gainExperience(*levelAdjustedCatalog.find("JackFrost"), expectedAdjustedXp);
    expectedHeroState.gainExperience(*heroDefinition, expectedAdjustedXp);
    expectedWatchfulState.gainExperience(*watchfulDefinition, expectedAdjustedXp / 2);
    check(!levelAdjustedBattle.active() &&
              levelAdjustedManager.instances.value(levelAdjustedJack).stats.level == expectedJackState.stats.level &&
              levelAdjustedManager.instances.value(levelAdjustedHero).stats.level == expectedHeroState.stats.level &&
              levelAdjustedManager.instances.value(levelAdjustedJack).experience == expectedJackState.experience &&
              levelAdjustedManager.instances.value(levelAdjustedHero).experience == expectedHeroState.experience,
          "Demi-Fiend level difference adjusts and equally distributes active survivor XP");
    check(levelAdjustedBattle.learnedSkills.value(levelAdjustedJack).size() > 1,
          "one battle reward reports multiple skills unlocked across levels");
    check(!reserve.isEmpty() && levelAdjustedManager.instances.value(reserve).experience == reserveStartXp,
          "uninvoked reserve does not receive active party XP");
    check(levelAdjustedManager.instances.value(watchfulReserve).stats.level == expectedWatchfulState.stats.level &&
              levelAdjustedManager.instances.value(watchfulReserve).experience == expectedWatchfulState.experience,
          "living owned reserve with Watchful receives half active reward and levels normally");
    check(levelAdjustedManager.instances.value(defeatedWatchfulReserve).experience == defeatedReserveStartXp &&
              levelAdjustedManager.instances.value(enemyOwnedReserve).experience == enemyReserveStartXp,
          "defeated or enemy-owned Watchful instances receive no reserve XP");
    DemonManager lifeAidManager(levelAdjustedCatalog);
    const auto lifeAidActor = lifeAidManager.summon("Dakini", {});
    const auto manaAidActor = lifeAidManager.summon("Scathach", {});
    const auto lifeAidEnemy = lifeAidManager.summon("Slime", {});
    const auto *lifeAidDefinition = levelAdjustedCatalog.find("Dakini");
    const auto *manaAidDefinition = levelAdjustedCatalog.find("Scathach");
    auto &lifeAidUnit = lifeAidManager.instances[lifeAidActor];
    auto &manaAidUnit = lifeAidManager.instances[manaAidActor];
    lifeAidUnit.stats.speed = 99;
    lifeAidUnit.stats.attack = 99;
    lifeAidUnit.stats.hp = 1;
    lifeAidUnit.tactic = "manual";
    manaAidUnit.stats.level = 99;
    manaAidUnit.stats.mp = 1;
    lifeAidManager.instances[lifeAidEnemy].stats.speed = 1;
    lifeAidManager.instances[lifeAidEnemy].stats.hp = 1;
    const int lifeAidMaximum = lifeAidUnit.maxHp(*lifeAidDefinition);
    const int manaAidMaximum = manaAidUnit.maxMp(*manaAidDefinition);
    TeamBattleController lifeAidBattle(lifeAidManager, levelAdjustedCatalog, [](quint32) { return 0u; });
    check(lifeAidBattle.start({lifeAidActor, manaAidActor}, {lifeAidEnemy}, &e),
          "Life Aid fixture starts a valid battle");
    check(lifeAidBattle.currentActor() == lifeAidActor, "Life Aid fixture selects its actor");
    check(lifeAidBattle.step(CombatChoice{"physical", lifeAidEnemy}).actor == lifeAidActor,
          "Life Aid fixture completes a real attack");
    for (int i = 0; i < 30 && (lifeAidBattle.active() || lifeAidBattle.busy()); ++i) {
        lifeAidManager.advance(2.5);
        lifeAidBattle.advance();
    }
    check(!lifeAidBattle.active() && lifeAidUnit.stats.hp == std::min(lifeAidMaximum, 1 + lifeAidMaximum / 10),
          "Life Aid restores one tenth of max HP after victory");
    check(manaAidUnit.stats.mp == std::min(manaAidMaximum, 1 + manaAidMaximum / 10),
          "Mana Aid restores one tenth of max MP after victory");
    DemonManager lossManager(c);
    const auto fallenWinner = lossManager.summon("Slime", {});
    const auto enemyWinner = lossManager.summon("Slime", {});
    lossManager.instances[enemyWinner].playerOwned = false;
    TeamBattleController lossBattle(lossManager, c, [](quint32) { return 0u; });
    check(lossBattle.start({fallenWinner}, {enemyWinner}, &e), "defeat XP fixture starts");
    // This fixture marks an existing combatant defeated directly, so the
    // controller has no recorded defeated enemy from which to derive a reward.
    const int expectedWinnerXp = simulation::battleExperienceReward(0, 0, 0, false);
    const auto enemyOriginal = lossManager.instances.value(enemyWinner);
    lossManager.instances[fallenWinner].stats.hp = 0;
    lossBattle.step();
    check(lossBattle.result() == "Time B venceu" && lossManager.instances[fallenWinner].experience == 0 &&
              lossManager.instances[fallenWinner].levelsGained == 0 &&
              lossManager.instances[enemyWinner].experience == enemyOriginal.experience &&
              lossManager.instances[enemyWinner].levelsGained == enemyOriginal.levelsGained &&
              lossManager.instances[enemyWinner].stats.level == enemyOriginal.stats.level &&
              lossManager.instances[enemyWinner].stats.attack == enemyOriginal.stats.attack &&
              lossManager.instances[enemyWinner].stats.magic == enemyOriginal.stats.magic &&
              lossManager.instances[enemyWinner].stats.defense == enemyOriginal.stats.defense &&
              lossManager.instances[enemyWinner].stats.speed == enemyOriginal.stats.speed &&
              lossManager.instances[enemyWinner].stats.luck == enemyOriginal.stats.luck,
          "defeat does not grant the enemy team XP, levels, or permanent stat growth");
    check(expectedWinnerXp > 0, "enemy-victory fixture exercises a nonzero hypothetical reward");
    DemonManager enemyNoGrowthManager(c);
    const auto playerWinner = enemyNoGrowthManager.summon("Slime", {});
    const auto enemyLoser = enemyNoGrowthManager.summon("Slime", {});
    enemyNoGrowthManager.instances[playerWinner].tactic = "manual";
    enemyNoGrowthManager.instances[enemyLoser].playerOwned = false;
    enemyNoGrowthManager.instances[enemyLoser].stats.hp = 1;
    const auto enemyLoserBefore = enemyNoGrowthManager.instances.value(enemyLoser);
    TeamBattleController enemyNoGrowthBattle(enemyNoGrowthManager, c, [](quint32) { return 0u; });
    check(enemyNoGrowthBattle.start({playerWinner}, {enemyLoser}, &e),
          "player-victory enemy-growth fixture starts");
    enemyNoGrowthManager.instances[enemyLoser].stats.hp = 0;
    enemyNoGrowthBattle.step();
    const auto enemyLoserAfter = enemyNoGrowthManager.instances.value(enemyLoser);
    check(enemyNoGrowthBattle.result() == "Time A venceu",
          "player-victory fixture ends with the player team as winner");
    check(enemyLoserAfter.experience == enemyLoserBefore.experience &&
          enemyLoserAfter.levelsGained == enemyLoserBefore.levelsGained &&
          enemyLoserAfter.stats.level == enemyLoserBefore.stats.level &&
          enemyLoserAfter.stats.attack == enemyLoserBefore.stats.attack &&
          enemyLoserAfter.stats.magic == enemyLoserBefore.stats.magic &&
          enemyLoserAfter.stats.defense == enemyLoserBefore.stats.defense &&
          enemyLoserAfter.stats.speed == enemyLoserBefore.stats.speed &&
          enemyLoserAfter.stats.luck == enemyLoserBefore.stats.luck,
          "a losing enemy also retains fixed level, XP, and permanent attributes");
    check(enemyNoGrowthManager.instances.value(playerWinner).experience > 0,
          "player-owned winner receives the actual battle XP reward");
    // Keep the 400-turn draw deterministic without using a removed character:
    // these inert units have no skills and cannot damage one another.
    QTemporaryDir drawFixtureDir;
    check(drawFixtureDir.isValid(), "draw fixture directory");
    const QString drawFixturePath = drawFixtureDir.filePath("draw-fixture.json");
    QFile drawFixture(drawFixturePath);
    check(drawFixture.open(QIODevice::WriteOnly), "draw fixture opens");
    const QJsonObject inertUnit{{"id", "TurnLimitDummy"}, {"name", "Turn Limit Dummy"},
        {"description", "Deterministic no-action battle fixture."}, {"skills", QJsonArray{}},
        {"model", "turn-limit-dummy.png"}, {"animations", QJsonArray{"idle"}},
        {"skillDetails", QJsonObject{}}, {"stats", QJsonObject{
            {"level", 1}, {"hp", 1000}, {"mp", 0}, {"strength", 1},
            {"magic", 1}, {"vitality", 1}, {"agility", 1}, {"luck", 1}}}};
    check(drawFixture.write(QJsonDocument(QJsonArray{inertUnit}).toJson()) > 0,
          "draw fixture writes");
    drawFixture.close();
    DemonCatalog drawCatalog;
    check(drawCatalog.load(drawFixturePath, &e), "draw fixture catalog loads");
    DemonManager stalled(drawCatalog);
    const auto left = stalled.summon("TurnLimitDummy", {100, 50});
    const auto right = stalled.summon("TurnLimitDummy", {300, 50});
    for (const auto &id : {left, right})
        check(stalled.instances[id].gainLevel(*drawCatalog.find("TurnLimitDummy")), "draw fixture promoted");
    TeamBattleController draw(stalled, drawCatalog, [](quint32) { return 0u; });
    check(draw.start({left}, {right}), "draw battle starts");
    for (int i = 0; i < 400; ++i) {
        draw.step();
        draw.advance();
    }
    check(draw.result() == "Empate" && draw.busy() && !draw.drawReady(), "turn limit queues both defeats");
    for (const auto &unit : stalled.instances)
        check(unit.stats.hp == 0 && unit.levelsGained == 1 && unit.experience == 0 && unit.removing,
              "draw preserves progression and plays defeat");
    stalled.advance(2.);
    draw.advance();
    check(stalled.instances.isEmpty() && draw.drawReady() == QPoint(340, 237),
          "draw only becomes visible after defeat animations");
    draw.completeDraw();
    check(!draw.busy(), "draw presentation releases lock");
    DemonManager rescue(c);
    rescue.limit = 3;
    const auto arch = rescue.summon("ArchVile", {});
    const auto victim = rescue.summon("Corpse", {25, 30});
    const auto assailant = rescue.summon("Zombieman", {});
    rescue.instances[assailant].stats.speed = 99;
    rescue.instances[assailant].tactic = "manual";
    const auto &victimSpecies = *c.find("Corpse");
    check(rescue.instances[victim].gainLevel(victimSpecies), "gain a level before defeat");
    rescue.instances[victim].experience = 31;
    const auto oldStats = rescue.instances[victim].effectiveStats(victimSpecies);
    rescue.instances[victim].stats.hp = 1;
    rescue.instances[victim].stats.mp = 7;
    TeamBattleController revival(rescue, c, [](quint32 n) { return 20u % n; });
    check(revival.start({arch, victim}, {assailant}), "revival battle starts");
    check(revival.applyItemCondition(arch, "poison", "self", 4) == QStringList{arch},
          "reviver poison fixture");
    check(revival.step(CombatChoice{"physical", victim}).target == victim,
          "controlled attack targets the weakened ally");
    rescue.advance(2.);
    revival.advance();
    rescue.advance(2.);
    revival.advance();
    check(rescue.instances.contains(victim) && rescue.instances[victim].removing,
          "fatal hurt completes before exorcism");
    rescue.advance(2.);
    revival.advance();
    check(!rescue.instances.contains(victim), "fallen ally is removed from desktop");
    const auto cast = revival.step();
    check(cast.actor == arch && cast.target == victim && cast.skill == "recarm",
          "Arch-Vile prioritizes Recarm");
    rescue.advance(2.);
    bool casterGotRevive = false, targetGotRevive = false;
    QString revivedId;
    auto reviveImpact = revival.advance();
    for (int i = 0; i < 8 && !targetGotRevive; ++i) {
        for (auto it = rescue.instances.cbegin(); it != rescue.instances.cend(); ++it)
            if (it.key() != arch && it.key() != assailant && it.value().species == "Corpse")
                revivedId = it.key();
        if (reviveImpact) {
            casterGotRevive |= reviveImpact->target == arch && reviveImpact->visual == "revive";
            targetGotRevive |= reviveImpact->target == revivedId && reviveImpact->visual == "revive";
        }
        rescue.advance(2.);
        reviveImpact = revival.advance();
    }
    check(!revivedId.isEmpty() && !casterGotRevive && targetGotRevive,
          "revive visual targets only the revived ally, including when caster takes poison damage");
    bool revived = false;
    for (const auto &instance : rescue.instances)
        if (instance.species == "Corpse")
            revived = instance.stats.hp == oldStats.hp / 2 && instance.stats.level == oldStats.level &&
                      instance.levelsGained == 1 && instance.experience == 31 && instance.stats.mp == 7 &&
                      instance.position == QPoint(25, 30) && revival.displayTeam(instance.id) == 1 &&
                      instance.revivalPending;
    check(revived && rescue.instances[arch].stats.mp == 360, "Recarm restores half HP and preserves team and MP");
    std::cout << checks << " checks passed\n";
}
