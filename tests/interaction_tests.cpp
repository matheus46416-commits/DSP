#include "interactions/Pixie.h"
#include "interactions/Cacodemon.h"
#include "interactions/Sandbag.h"
#include "interactions/Snowman.h"
#include "interactions/Enderman.h"
#include "interactions/Slime.h"
#include "interactions/Rescue.h"
#include "interactions/ZeldaSheik.h"
#include "interactions/Mario.h"
#include "interactions/Steve.h"
#include "interactions/DoomPlatoon.h"
#include "interactions/SolidSnake.h"
#include "interactions/Mewtwo.h"
#include "interactions/CaptainFalcon.h"
#include "interactions/HellKnightRivalry.h"
#include "interactions/DoomGuy.h"
#include "interactions/LostSoul.h"
#include "interactions/Luigi.h"
#include "interactions/Infection.h"
#include "interactions/AngelChoir.h"
#include "interactions/Ofanim.h"
#include "InteractionManager.h"
#include "InteractionEffectFrames.h"
#include "CreeperInteraction.h"
#include "interactions/Sonic.h"
#include "interactions/Pikachu.h"
#include "interactions/ArchVile.h"
#include <cstdlib>
#include <memory>
#include <cstdio>
#include <source_location>
#include "interactions/Alice.h"
#include "interactions/Ghast.h"
#include "interactions/MasterHand.h"
#include "interactions/Intimidation.h"
using namespace dsp;
static void check(bool value, std::source_location at = std::source_location::current()) {
    if (!value) {
        std::fprintf(stderr,"interaction check failed at line %u\n",at.line());
        std::abort();
    }
}
struct TestInteraction : DemonInteraction {
    int starts = 0, ends = 0, cancels = 0;
    bool canTrigger(const InteractionContext &ctx, const InteractionDemon &d) const override {
        return interactionTrigger::cursorNear(10)(ctx, d);
    }
    void start(const InteractionContext &, const InteractionDemon &) override { ++starts; }
    InteractionPhase update(const InteractionContext &, const InteractionDemon &,
                            InteractionPhase phase, double) override {
        return phase == InteractionPhase::Armed ? InteractionPhase::Running : InteractionPhase::Cooldown;
    }
    void cancel(const QString &, InteractionCancel) override { ++cancels; }
    void end(const QString &) override { ++ends; }
};
struct OffsetParticleInteraction : DemonInteraction {
    InteractionManager &manager;
    explicit OffsetParticleInteraction(InteractionManager &m) : manager(m) { id = "offset-test"; characterId = "OffsetTest"; }
    bool canTrigger(const InteractionContext &, const InteractionDemon &) const override { return true; }
    void start(const InteractionContext &, const InteractionDemon &) override {
        manager.spawn({InteractionParticle::Kind::Spark, QPointF(10,20), {}, 1.});
    }
    InteractionPhase update(const InteractionContext &, const InteractionDemon &, InteractionPhase, double) override {
        return InteractionPhase::Running;
    }
};
int main() {
    {
        const QJsonObject manifest{
            {"spark", QJsonObject{{"filter", "smooth"}, {"frames", QJsonArray{
                QJsonObject{{"file", "a.png"}}, QJsonObject{{"file", "b.png"}},
                QJsonObject{{"file", "c.png"}}}}}},
            {"end", QJsonObject{{"frames", QJsonArray{
                QJsonObject{{"file", "d.png"}}, QJsonObject{{"file", "e.png"}},
                QJsonObject{{"file", "f.png"}}}}}}
        };
        const InteractionEffectFrames frames(manifest);
        InteractionSprite sprite;
        sprite.id = "spark";
        sprite.first = 1;
        sprite.count = 2;
        sprite.fps = 4.;
        sprite.loop = true;
        auto selected = frames.select(sprite, 0., 1.);
        check(selected && selected->file == "b.png" && selected->smooth);
        selected = frames.select(sprite, .25, 1.);
        check(selected && selected->file == "c.png");
        selected = frames.select(sprite, .5, 1.);
        check(selected && selected->file == "b.png");
        sprite.loop = false;
        selected = frames.select(sprite, 2., 1.);
        check(selected && selected->file == "c.png");
        sprite.loop = true;
        sprite.ending = "end";
        selected = frames.select(sprite, 2., .75);
        check(selected && selected->file == "b.png");
        selected = frames.select(sprite, 2., .5);
        check(selected && selected->file == "f.png" && !selected->smooth);
        selected = frames.select(sprite, 2., .01);
        check(selected && selected->file == "f.png");
        sprite.first = 3;
        check(!frames.select(sprite, 0., 1.));
        sprite.first = 0;
        sprite.count = 0;
        check(!frames.select(sprite, 0., 1.));
        sprite.count = 1;
        sprite.id = "missing";
        check(!frames.select(sprite, 0., 1.));
    }
    {
        auto manager = std::make_unique<InteractionManager>();
        InteractionParticle particle;
        particle.remaining = .25;
        particle.snapshot = QImage(16, 16, QImage::Format_ARGB32);
        check(manager->spawn(particle));
        check(!manager->particles[0].snapshot.isNull());
        manager->tick({}, .125, true, false, 4, [](const QString &) { return true; });
        check(!manager->particles[0].snapshot.isNull());
        manager->tick({}, .125, true, false, 4, [](const QString &) { return true; });
        check(manager->particles[0].remaining == 0. && manager->particles[0].snapshot.isNull());
        check(manager->spawn(particle));
        manager->cancelAll(InteractionCancel::Battle);
        check(manager->particles[0].remaining == 0. && manager->particles[0].snapshot.isNull());
    }
    {
        auto manager = std::make_unique<InteractionManager>();
        OffsetParticleInteraction rule(*manager);
        manager->add(rule);
        InteractionDemon actor{"actor", "OffsetTest", QRect(0,0,10,10)};
        actor.effectOffset = QPointF(3,-4);
        InteractionContext context{};
        context.demons = std::span<const InteractionDemon>(&actor,1);
        manager->tick(context,.01,true,false,4,[](const QString &){return true;});
        check(manager->particles[0].position == QPointF(10,20));
        check(manager->particles[0].visualOffset == QPointF(3,-4));
        manager->spawn({InteractionParticle::Kind::Spark, QPointF(1,2), {}, 1.});
        check(manager->particles[1].visualOffset.isNull());
    }
    std::fprintf(stderr, "interactions: start; sizeof(InteractionManager)=%zu\n", sizeof(InteractionManager));
    std::fflush(stderr);
    {
        std::fprintf(stderr, "interactions: manager\n");
        std::fflush(stderr);
        auto managerStorage = std::make_unique<InteractionManager>();
        auto &manager = *managerStorage;
        const InteractionDemon actors[]{
            {"source", "Pixie", {100,100,10,10}},
            {"near", "Ally", {120,100,10,10}},
            {"far", "Ally", {900,100,10,10}},
            {"unavailable", "Ally", {130,100,10,10}, false, false}
        };
        QList<EffectRequest> effects;
        InteractionContext ctx{};
        ctx.demons = actors;
        ctx.applyEffect = [&](const EffectRequest &effect) { effects.append(effect); };
        auto pixie = pixieInteraction(manager, "Pixie", 20);
        check(pixie.cooldownMs == 9000 && pixie.canTrigger(ctx, actors[0]));
        check(pixie.update(ctx, actors[0], InteractionPhase::Armed, .01) == InteractionPhase::Cooldown);
        check(effects.size() == 1 && effects[0].target == "near" &&
              effects[0].type == InteractionEffect::Heal && effects[0].minimum == 20 &&
              effects[0].maximum == 20);
        const auto &aura = manager.particles.front();
        check(aura.kind == InteractionParticle::Kind::Aura && aura.color == 0xff70ffe0 &&
              aura.velocity == QPointF(0,-32) && aura.remaining == .7);
        effects.clear();
        auto rule = composeRule(manager, {"test", 0, interactionTrigger::nearby(65), 65,
            {StatusBehavior{InteractionEffect::Slow, .5}, DisplaceBehavior{40}, DisplaceBehavior{-10}}});
        rule.update(ctx, actors[0], InteractionPhase::Armed, .01);
        check(effects.size() == 3 && effects[0].type == InteractionEffect::Slow &&
              effects[0].duration == .5 && effects[1].position == QPoint(-20,0) &&
              effects[2].position == QPoint(10,0));
    }

    TestInteraction rule;
    rule.id = "test";
    rule.characterId = "Creeper";
    std::fprintf(stderr, "interactions: manager\n");
    std::fflush(stderr);
    auto managerStorage = std::make_unique<InteractionManager>();
    auto &manager = *managerStorage;
    manager.add(rule);
    std::array demons{InteractionDemon{"a", "Creeper", QRect(10, 10, 20, 20)},
                       InteractionDemon{"b", "Creeper", QRect(10, 10, 20, 20)}};
    InteractionContext context{demons, {}, {}, QPoint(2, 12)};
    auto tick = [&](double dt, bool enabled = true, bool battle = false) {
        manager.tick(context, dt, enabled, battle, 1, [](const QString &) { return true; });
    };
    tick(.1);
    check(rule.starts == 1 && manager.activeCount() == 1);
    tick(.1);
    tick(.1);
    check(rule.ends == 1 && rule.starts == 2);
    check(manager.spawn({InteractionParticle::Kind::Smoke, {}, {}, 1}));
    tick(.1, false);
    check(rule.cancels == 1 && manager.activeCount() == 0 && manager.particles.front().remaining == 0);
    tick(.5);
    check(rule.starts == 2);
    tick(.5);
    check(rule.starts == 3);
    tick(.1, true, true);
    check(rule.cancels == 2 && manager.activeCount() == 0);
    tick(1);
    demons[0].dragging = true;
    demons[1].dragging = true;
    tick(.1);
    check(rule.cancels == 3 && manager.activeCount() == 0);

    CreeperInteraction creeper;
    std::fprintf(stderr, "interactions: migration\n");
    std::fflush(stderr);
    auto migrationStorage = std::make_unique<InteractionManager>();
    auto &migration = *migrationStorage;
    migration.add(creeper);
    int explosions = 0;
    creeper.touchesCursor = [](const QString &, QPoint) { return true; };
    creeper.explode = [&](const auto &, const auto &) { ++explosions; };
    demons[1].available = false;
    auto advanceCreeper = [&](double dt, bool enabled = true) {
        migration.tick(context, dt, enabled, false, 1, [](const QString &) { return true; });
    };
    advanceCreeper(.002);
    check(creeper.charging("a"));
    advanceCreeper(3.6);
    check(creeper.charging("a") && explosions == 0);
    advanceCreeper(.06);
    check(explosions == 1 && !creeper.charging("a"));
    advanceCreeper(.002);
    advanceCreeper(3.2);
    advanceCreeper(0, false);
    check(!creeper.charging("a") && explosions == 1);
    migration.tick(context, 0., true, true, 1, [](const QString &) { return true; });
    advanceCreeper(0.);
    check(creeper.charging("a"));
    advanceCreeper(3.66);
    check(explosions == 2);

    ArchVileInteraction arch;
    std::fprintf(stderr, "interactions: reactions\n");
    std::fflush(stderr);
    auto reactionsStorage = std::make_unique<InteractionManager>();
    auto &reactions = *reactionsStorage;
    reactions.add(arch);
    std::array casters{InteractionDemon{"arch", "ArchVile", QRect(0, 0, 20, 20)}};
    InteractionContext encounter{casters};
    int revived = 0;
    encounter.applyEffect = [&](const EffectRequest &effect) {
        check(effect.type == InteractionEffect::Revive && effect.target == "creeper");
        ++revived;
    };
    auto advance = [&](double dt, bool enabled = true) {
        reactions.tick(encounter, dt, enabled, false, 3, [](const QString &) { return true; });
    };
    reactions.publish({InteractionEventType::Explosion, "creeper", {}});
    advance(0.);
    advance(1.);
    reactions.suspend(2.5);
    advance(2.5);
    advance(1.4);
    check(revived == 0);
    advance(.2);
    check(revived == 1);
    advance(12.);
    reactions.publish({InteractionEventType::Explosion, "creeper", {}});
    advance(0.);
    reactions.suspend(2.);
    advance(.1, false);
    advance(3.);
    check(revived == 1);

    std::fprintf(stderr, "interactions: shots\n");
    std::fflush(stderr);
    auto shotsStorage = std::make_unique<InteractionManager>();
    auto &shots = *shotsStorage;
    std::array fighters{
        InteractionDemon{"caster", "Revenant", QRect(0, 0, 10, 10)},
        InteractionDemon{"target", "Imp", QRect(100, 0, 10, 10)},
        InteractionDemon{"near", "Pinky", QRect(111, 0, 10, 10)}};
    InteractionContext firing{fighters};
    int direct = 0, splash = 0;
    firing.applyEffect = [&](const EffectRequest &effect) {
        if (effect.target == "target")
            direct += effect.maximum;
        else if (effect.target == "near")
            splash += effect.maximum;
    };
    const auto allowed = [](const QString &) { return true; };
    check(shots.launch({"caster", "target", QPointF(4, 4), QPointF(500, 0), 1., 30, 24}));
    shots.tick(firing, .3, true, false, 3, allowed);
    check(direct == 30 && splash == 15);
    check(shots.launch({"caster", "target", QPointF(4, 4), QPointF(500, 0), 1., 30, 24}));
    shots.tick(firing, .3, true, true, 3, allowed);
    check(direct == 30 && splash == 15);

    std::fprintf(stderr, "interactions: racing\n");
    std::fflush(stderr);
    auto racingStorage = std::make_unique<InteractionManager>();
    auto &racing = *racingStorage;
    SonicInteraction sonic(racing);
    racing.add(sonic);
    std::array runners{InteractionDemon{"runner", "Sonic", QRect(40, 40, 20, 20)}};
    std::array desktop{QRect(0, 0, 640, 480)};
    InteractionContext runContext{runners, desktop, desktop, QPoint(180, 50), 1000.};
    int movedX = 0;
    runContext.applyEffect = [&](const EffectRequest &effect) { movedX += effect.position.x(); };
    racing.tick(runContext, 0., true, false, 2, allowed);
    racing.tick(runContext, .1, true, false, 2, allowed);
    check(movedX == 75);
    runners[0].dragging = true;
    racing.tick(runContext, .1, true, false, 2, allowed);
    check(movedX == 75 && racing.activeCount() == 0);
    runners[0].dragging = false;
    racing.tick(runContext, 7., true, false, 2, allowed);
    racing.tick(runContext, .1, true, true, 2, allowed);
    check(movedX == 75 && racing.activeCount() == 0);

    std::fprintf(stderr, "interactions: lightning\n");
    std::fflush(stderr);
    auto lightningStorage = std::make_unique<InteractionManager>();
    auto &lightning = *lightningStorage;
    PikachuInteraction pikachu(lightning);
    lightning.add(pikachu);
    std::array chain{
        InteractionDemon{"p", "Pikachu", QRect(0, 0, 20, 20)},
        InteractionDemon{"x", "Pixie", QRect(90, 0, 20, 20)},
        InteractionDemon{"y", "Angel", QRect(235, 0, 20, 20)}};
    InteractionContext shock{chain, {}, {}, QPoint(10, 10)};
    QStringList strikes;
    shock.applyEffect = [&](const EffectRequest &effect) {
        check(effect.type == InteractionEffect::Damage);
        strikes.append(effect.target);
    };
    lightning.tick(shock, 0., true, false, 2, allowed);
    lightning.tick(shock, 1., true, false, 2, allowed);
    check(strikes.isEmpty());
    lightning.tick(shock, .2, true, false, 2, allowed);
    check(strikes == QStringList({"x", "y"}));

    std::fprintf(stderr, "interactions: choir\n");
    std::fflush(stderr);
    auto choirStorage = std::make_unique<InteractionManager>();
    auto &choir = *choirStorage;
    auto singing = angelChoir(choir, "Angel", 0xfff9f2bf);
    choir.add(singing);
    std::array singers{
        InteractionDemon{"singer", "Angel", QRect(0, 0, 20, 20)},
        InteractionDemon{"near", "Metatron", QRect(65, 0, 20, 20)},
        InteractionDemon{"far", "Archangel", QRect(400, 0, 20, 20)},
        InteractionDemon{"ally", "Pixie", QRect(100, 0, 20, 20)}};
    InteractionContext harmony{singers};
    QStringList defended;
    harmony.randomInclusive = [](int lo, int) { return lo; };
    harmony.applyEffect = [&](const EffectRequest &effect) {
        check(effect.type == InteractionEffect::Defense && effect.duration == 4.);
        defended.append(effect.target);
    };
    choir.tick(harmony, .1, true, false, 3, allowed);
    check(choir.activeCount() == 0);
    singers[2].body.moveLeft(180);
    choir.tick(harmony, .1, true, false, 3, allowed);
    choir.tick(harmony, .1, true, false, 3, allowed);
    check(defended == QStringList({"singer", "near", "ally"}));

    std::fprintf(stderr, "interactions: wheels\n");
    std::fflush(stderr);
    auto wheelsStorage = std::make_unique<InteractionManager>();
    auto &wheels = *wheelsStorage;
    auto push = ofanimInteraction(wheels);
    wheels.add(push);
    std::array contact{
        InteractionDemon{"wheel", "Ofanim", QRect(50, 0, 20, 20)},
        InteractionDemon{"left", "Pixie", QRect(25, 0, 20, 20)},
        InteractionDemon{"right", "Slime", QRect(75, 0, 20, 20)}};
    InteractionContext flame{contact};
    QList<QPoint> offsets;
    flame.randomInclusive = harmony.randomInclusive;
    flame.applyEffect = [&](const EffectRequest &effect) { offsets.append(effect.position); };
    wheels.tick(flame, .1, true, false, 3, allowed);
    wheels.tick(flame, .1, true, false, 3, allowed);
    check(offsets == QList<QPoint>({QPoint(-75, -18), QPoint(75, -18)}));

    std::fprintf(stderr, "interactions: infection\n");
    std::fflush(stderr);
    auto infectionStorage = std::make_unique<InteractionManager>();
    auto &infection = *infectionStorage;
    auto zombie = undeadInteraction("Zombie");
    infection.add(zombie);
    std::array group{
        InteractionDemon{"z", "Zombie", QRect(0, 0, 20, 20)},
        InteractionDemon{"w", "Pixie", QRect(20, 0, 20, 20), false, true, false, true},
        InteractionDemon{"h", "Angel", QRect(20, 0, 20, 20)},
        InteractionDemon{"a", "ZombieDog", QRect(20, 0, 20, 20), false, true, false, true}};
    InteractionContext contactContext{group};
    QStringList infected;
    contactContext.applyEffect = [&](const EffectRequest &effect) {
        check(effect.type == InteractionEffect::Infection && effect.duration == 6.);
        infected.append(effect.target);
    };
    infection.tick(contactContext, .1, true, false, 3, allowed);
    infection.tick(contactContext, .1, true, false, 3, allowed);
    check(infected == QStringList({"w"}));
    group[1].infected = true;
    infection.tick(contactContext, 4., true, false, 3, allowed);
    infection.tick(contactContext, .1, true, false, 3, allowed);
    check(infected == QStringList({"w"}));

    std::fprintf(stderr, "interactions: recovery\n");
    std::fflush(stderr);
    auto recoveryStorage = std::make_unique<InteractionManager>();
    auto &recovery = *recoveryStorage;
    auto priest = undeadInteraction("ZombiePriest");
    recovery.add(priest);
    std::array officiants{InteractionDemon{"p", "ZombiePriest", QRect(15, 20, 20, 20)}};
    std::array fallen{
        InteractionFallen{"not-undead", "Pixie", QPoint(30, 25)},
        InteractionFallen{"too-far", "Ghoul", QPoint(400, 400)},
        InteractionFallen{"nearby", "ZombieDog", QPoint(65, 25)}};
    InteractionContext recoveryContext{officiants};
    recoveryContext.fallen = fallen;
    QStringList revivedIds;
    recoveryContext.applyEffect = [&](const EffectRequest &effect) {
        check(effect.type == InteractionEffect::Revive);
        revivedIds.append(effect.target);
    };
    recovery.tick(recoveryContext, .1, true, false, 3, allowed);
    recovery.tick(recoveryContext, .1, true, false, 3, allowed);
    check(revivedIds == QStringList({"nearby"}));

    std::fprintf(stderr, "interactions: haunting\n");
    std::fflush(stderr);
    auto hauntingStorage = std::make_unique<InteractionManager>();
    auto &haunting = *hauntingStorage;
    auto luigi = luigiInteraction(haunting);
    haunting.add(luigi);
    std::array haunted{
        InteractionDemon{"l", "Luigi", QRect(20, 20, 20, 20)},
        InteractionDemon{"b", "Pixie", QRect(45, 20, 20, 20)},
        InteractionDemon{"g", "Spectre", QRect(100, 20, 20, 20)}};
    InteractionContext suction{haunted, {}, {}, QPoint(500, 500)};
    QList<EffectRequest> applications;
    suction.applyEffect = [&](const auto &effect) { applications.append(effect); };
    haunting.tick(suction, .1, true, false, 3, allowed);
    haunting.tick(suction, .1, true, false, 3, allowed);
    check(applications.size() == 2 && applications[0].target == "g" &&
          applications[0].position.x() == -52 && applications[1].type == InteractionEffect::Stun);
    haunting.tick(suction, .1, false, false, 3, allowed);
    check(std::none_of(haunting.particles.begin(), haunting.particles.end(),
                       [](const auto &p) { return p.remaining > 0; }));

    std::fprintf(stderr, "interactions: elements\n");
    std::fflush(stderr);
    auto elementsStorage = std::make_unique<InteractionManager>();
    auto &elements = *elementsStorage;
    using Element = InteractionProjectile::Element;
    std::array rivals{
        InteractionDemon{"fire", "Charizard", QRect(0, 0, 10, 10)},
        InteractionDemon{"water", "Squirtle", QRect(90, 0, 10, 10)}};
    InteractionContext duel{rivals};
    int damageEvents = 0;
    duel.applyEffect = [&](const auto &) { ++damageEvents; };
    check(elements.launch({"fire", "water", QPointF(5, 5), QPointF(300, 0),
                           1., 28, 0, 0xffff8840, false, Element::Fire}));
    check(elements.launch({"water", "fire", QPointF(95, 5), QPointF(-300, 0),
                           1., 21, 0, 0xff54d7ff, false, Element::Water}));
    elements.tick(duel, .3, true, false, 3, allowed);
    check(damageEvents == 0 && elements.projectiles[0].remaining == 0 &&
          elements.projectiles[1].remaining == 0);
    check(elements.particles[0].kind == InteractionParticle::Kind::Smoke &&
          elements.particles[0].remaining > 0.);

    std::fprintf(stderr, "interactions: cleanup\n");
    std::fflush(stderr);
    auto cleanupStorage = std::make_unique<InteractionManager>();
    auto &cleanup = *cleanupStorage;
    auto marine = doomGuyInteraction(cleanup);
    cleanup.add(marine);
    std::array squad{
        InteractionDemon{"marine", "DoomMarine", QRect(0, 0, 15, 15), false, true, true},
        InteractionDemon{"imp", "Imp", QRect(40, 0, 15, 15), false, true, true},
        InteractionDemon{"angel", "Angel", QRect(60, 0, 15, 15)},
        InteractionDemon{"pinky", "Pinky", QRect(80, 0, 15, 15), false, false, true}};
    InteractionContext encounterDoom{squad};
    QStringList hitIds;
    encounterDoom.applyEffect = [&](const auto &effect) { hitIds.append(effect.target); };
    cleanup.tick(encounterDoom, .1, true, false, 3, allowed);
    check(cleanup.activeCount() == 0);
    squad[3].available = true;
    cleanup.tick(encounterDoom, .1, true, false, 3, allowed);
    cleanup.tick(encounterDoom, .1, true, false, 3, allowed);
    check(hitIds == QStringList({"imp", "pinky"}));

    std::fprintf(stderr, "interactions: rush\n");
    std::fflush(stderr);
    auto rushStorage = std::make_unique<InteractionManager>();
    auto &rush = *rushStorage;
    auto lostSoul = lostSoulInteraction(rush);
    rush.add(lostSoul);
    std::array lane{
        InteractionDemon{"soul", "LostSoul", QRect(0, 0, 15, 15)},
        InteractionDemon{"front", "Imp", QRect(35, 0, 15, 15)},
        InteractionDemon{"back", "Imp", QRect(70, 0, 15, 15)}};
    InteractionContext chargeLane{lane, {}, {}, QPoint(90, 7)};
    hitIds.clear();
    chargeLane.applyEffect = [&](const auto &effect) {
        if (effect.type == InteractionEffect::Damage)
            hitIds.append(effect.target);
        else
            check(effect.target == "soul" && effect.position.x() < 35);
    };
    rush.tick(chargeLane, .1, true, false, 3, allowed);
    rush.tick(chargeLane, .1, true, false, 3, allowed);
    check(hitIds == QStringList({"front"}));

    std::fprintf(stderr, "interactions: feud\n");
    std::fflush(stderr);
    auto feudStorage = std::make_unique<InteractionManager>();
    auto &feud = *feudStorage;
    HellKnightRivalry rivalry(feud);
    feud.add(rivalry);
    std::array demonsAtOdds{
        InteractionDemon{"knight", "HellKnight", QRect(0, 0, 20, 20)},
        InteractionDemon{"baron", "BaronOfHell", QRect(50, 0, 20, 20)}};
    InteractionContext feudContext{demonsAtOdds};
    QStringList blows;
    feudContext.applyEffect = [&](const EffectRequest &effect) {
        check(effect.type == InteractionEffect::Damage && effect.minimum == 4 && !effect.area);
        blows.append(effect.target);
    };
    feud.publish({InteractionEventType::Damage, "imp", "baron", 12});
    feud.tick(feudContext, .2, true, false, 3, allowed);
    check(feud.activeCount() == 0);
    feud.publish({InteractionEventType::Damage, {}, "baron", 100, true});
    feud.tick(feudContext, .2, true, false, 3, allowed);
    feud.tick(feudContext, .3, true, false, 3, allowed);
    feud.tick(feudContext, .5, true, false, 3, allowed);
    check(blows == QStringList({"baron", "knight"}));
    demonsAtOdds[1].dragging = true;
    feud.tick(feudContext, .5, true, false, 3, allowed);
    check(blows.size() == 2 && feud.activeCount() == 0);

    std::fprintf(stderr, "interactions: motion\n");
    std::fflush(stderr);
    auto motionStorage = std::make_unique<InteractionManager>();
    auto &motion = *motionStorage;
    auto psychic = mewtwoInteraction(motion);
    motion.add(psychic);
    std::array lifted{
        InteractionDemon{"mew", "Mewtwo", QRect(0, 70, 20, 20)},
        InteractionDemon{"ally", "Pixie", QRect(65, 70, 20, 20)}};
    InteractionContext telekinesis{lifted, {}, {}, QPoint(10,75)};
    int illusions = 0;
    telekinesis.randomInclusive = [](int minimum,int) { return minimum; };
    telekinesis.applyEffect = [&](const auto &effect) {
        check(effect.target == "mew" && effect.type == InteractionEffect::DesktopIllusion);
        ++illusions;
    };
    motion.tick(telekinesis, .1, true, false, 2, allowed);
    check(motion.isActive("mew"));
    telekinesis.cursor = QPoint(500,500);
    motion.tick(telekinesis, .1, true, false, 2, allowed);
    check(illusions == 0 && !motion.isActive("mew"));

    std::fprintf(stderr, "interactions: aliceManager\n");
    std::fflush(stderr);
    auto aliceManagerStorage = std::make_unique<InteractionManager>();
    auto &aliceManager = *aliceManagerStorage;
    auto alice = aliceInteraction(aliceManager);
    std::array aliceActors{InteractionDemon{"alice","Alice",QRect(0,0,20,35)},
                       InteractionDemon{"friend","Pixie",QRect(60,0,20,35)}};
    InteractionContext song{aliceActors, {}, {}, QPoint(10,15)};
    song.randomInclusive = [](int minimum,int) { return minimum; };
    int faints = 0;
    song.applyEffect = [&](const auto &effect) { faints += effect.type == InteractionEffect::Faint; };
    alice.start(song,aliceActors.front());
    alice.update(song,aliceActors.front(),InteractionPhase::Running,2.);
    song.cursor = QPoint(500,500);
    check(alice.update(song,aliceActors.front(),InteractionPhase::Running,3.) == InteractionPhase::Idle);
    check(faints == 0);
    alice.end("alice");
    song.cursor = QPoint(10,15);
    alice.start(song,aliceActors.front());
    alice.update(song,aliceActors.front(),InteractionPhase::Running,4.6);
    check(faints == 1);
    bool note=false, soul=false, bear=false, aura=false;
    for (const auto &particle : aliceManager.particles) {
        if (particle.remaining <= 0) continue;
        check(particle.originalVisual);
        note |= particle.sprite.id == "note";
        soul |= particle.sprite.id == "soul";
        bear |= particle.sprite.id.startsWith("bear-");
        aura |= particle.kind == InteractionParticle::Kind::Aura;
    }
    check(note && soul && bear && aura);
    {
        auto manager = std::make_unique<InteractionManager>();
        auto teleport = endermanInteraction(*manager);
        std::array actors{InteractionDemon{"teleport","Enderman",QRect(10,10,20,35)}};
        std::array areas{QRect(0,0,800,600)};
        InteractionContext ctx{actors,areas,areas,{}};
        ctx.randomInclusive = [](int,int hi){return hi;};
        ctx.applyEffect=[](const auto &){};
        teleport.update(ctx,actors.front(),InteractionPhase::Running,.01);
        int sparks=0;
        for (const auto &particle : manager->particles) {
            if (particle.remaining<=0) continue;
            check(particle.originalVisual && particle.color==0xffa94cfa);
            ++sparks;
        }
        check(sparks==16);
    }

    std::fprintf(stderr, "interactions: shooting\n");
    std::fflush(stderr);
    auto shootingStorage = std::make_unique<InteractionManager>();
    auto &shooting = *shootingStorage;
    auto ghast = ghastInteraction(shooting);
    InteractionDemon ghost{"ghast","Ghast",QRect(0,0,50,50)};
    ghost.mouth = QPoint(30,22);
    int mouthOpens = 0;
    song.applyEffect = [&](const auto &effect) {
        check(effect.target == "ghast" && effect.variant == "ghast-mouth");
        ++mouthOpens;
    };
    ghast.start(song,ghost);
    std::array onlyGhast{ghost};
    song.demons = onlyGhast;
    ghast.update(song,ghost,InteractionPhase::Running,.17);
    check(shooting.projectiles.front().remaining == 0. && mouthOpens == 0);
    ghast.update(song,ghost,InteractionPhase::Running,.02);
    check(mouthOpens == 1 && shooting.projectiles.front().reflectable && shooting.projectiles.front().sprite.id == "fireball");

    check(shooting.projectiles.front().velocity.x() > 0 &&
          shooting.projectiles.front().velocity.y() < 0 &&
          shooting.projectiles.front().gravity > 0.);
    std::fprintf(stderr, "interactions: leftShot\n");
    std::fflush(stderr);
    auto leftShotStorage = std::make_unique<InteractionManager>();
    auto &leftShot = *leftShotStorage;
    auto facingLeft = ghastInteraction(leftShot);
    ghost.facesRight = false;
    facingLeft.start(song, ghost);
    facingLeft.update(song, ghost, InteractionPhase::Running, .19);
    check(leftShot.projectiles.front().velocity.x() < 0);

    std::fprintf(stderr, "interactions: straightShots\n");
    std::fflush(stderr);
    auto straightShotsStorage = std::make_unique<InteractionManager>();
    auto &straightShots = *straightShotsStorage;
    auto caco = cacodemonInteraction(straightShots);
    InteractionDemon cacoActor{"caco","Cacodemon",QRect(10,20,50,60)};
    std::array cacos{cacoActor};
    const std::array cacoMonitor{QRect(0,0,1920,1080)};
    InteractionContext cacoContext{cacos, cacoMonitor, {}, QPoint(500,500)};
    cacoContext.applyEffect = [](const auto &) {};
    check(caco.canTrigger(cacoContext,cacoActor));
    caco.start(cacoContext,cacoActor);
    caco.update(cacoContext,cacoActor,InteractionPhase::Running,.5);
    caco.update(cacoContext,cacoActor,InteractionPhase::Running,.35);
    check(straightShots.projectiles.front().remaining == 0.);
    cacoActor.mouth = QPoint(57,61);
    caco.update(cacoContext,cacoActor,InteractionPhase::Running,.03);
    const auto &bolt = straightShots.projectiles.front();
    check(bolt.velocity.x() > 0 && bolt.velocity.y() == 0 && bolt.gravity == 0 &&
          bolt.hitAlongPath && !bolt.reflectable && bolt.sprite.id == "caco-fireball" &&
          bolt.sprite.count == 2 && bolt.sprite.loop && bolt.remaining > 6. &&
          bolt.position == QPointF(*cacoActor.mouth));

    for (int i = 0; i < 20; ++i)
        straightShots.tick(cacoContext, .1, true, false, 2, allowed);
    check(bolt.remaining > 0 && bolt.position.x() > 600);
    for (int i = 0; i < 50 && bolt.remaining > 0; ++i)
        straightShots.tick(cacoContext, .1, true, false, 2, allowed);
    check(bolt.remaining <= 0 && bolt.position.x() >= 1920);

    std::fprintf(stderr, "interactions: lifting\n");
    std::fflush(stderr);
    auto liftingStorage = std::make_unique<InteractionManager>();
    auto &lifting = *liftingStorage;
    auto hand = masterHandInteraction(lifting);
    std::array gripActors{
        InteractionDemon{"hand", "MasterHand", QRect(0,0,50,50)},
        InteractionDemon{"grip-target", "Pixie", QRect(400,100,20,20)}};
    InteractionContext carry{gripActors};
    carry.randomInclusive = [](int low,int) { return low; };
    int grabs = 0, releases = 0;
    carry.applyEffect = [&](const auto &effect) {
        if (effect.type == InteractionEffect::Carried) {
            if (effect.duration > 0.) {
                check(effect.variant == "hand");
                ++grabs;
            } else {
                ++releases;
            }
        }
    };
    hand.start(carry, gripActors[0]);
    hand.update(carry, gripActors[0], InteractionPhase::Running, 1.1);
    check(grabs == 0);
    gripActors[0].body.moveCenter(gripActors[1].body.center() - QPoint(0,24));
    hand.update(carry, gripActors[0], InteractionPhase::Running, .1);
    check(grabs == 1);
    hand.update(carry, gripActors[0], InteractionPhase::Running, 1.5);
    check(releases == 1);

    std::fprintf(stderr, "interactions: sliding\n");
    std::fflush(stderr);
    auto slidingStorage = std::make_unique<InteractionManager>();
    auto &sliding = *slidingStorage;
    auto slime = slimeInteraction(sliding,"Slime");
    const std::array slimeActors{InteractionDemon{"slime","Slime",QRect(0,0,30,20)}};
    InteractionContext slide{slimeActors};
    int horizontal = 0;
    slide.applyEffect = [&](const auto &effect) {
        check(effect.type == InteractionEffect::Teleport && effect.position.y() == 0);
        horizontal += effect.position.x();
    };
    slime.start(slide,slimeActors[0]);
    slime.update(slide,slimeActors[0],InteractionPhase::Running,.1);
    check(horizontal > 0);

    std::fprintf(stderr, "interactions: falcon\n");
    std::fflush(stderr);
    auto falconStorage = std::make_unique<InteractionManager>();
    auto &falcon = *falconStorage;
    auto punch = captainFalconInteraction(falcon);
    falcon.add(punch);
    std::array sparring{
        InteractionDemon{"cap", "CaptainFalcon", QRect(0, 0, 20, 20)},
        InteractionDemon{"foe", "Imp", QRect(75, 0, 20, 20)}};
    InteractionContext punchContext{sparring};
    int strikesDelivered = 0;
    punchContext.applyEffect = [&](const auto &effect) {
        if (effect.type == InteractionEffect::Damage) {
            check(effect.target == "foe" && effect.minimum == 60);
            ++strikesDelivered;
        }
    };
    falcon.tick(punchContext, 0., true, false, 2, allowed);
    falcon.tick(punchContext, .5, true, false, 2, allowed);
    check(strikesDelivered == 0);
    falcon.tick(punchContext, .2, true, false, 2, allowed);
    falcon.tick(punchContext, .3, true, false, 2, allowed);
    check(strikesDelivered == 1 && !falcon.isActive("cap"));

    std::fprintf(stderr, "interactions: platoon\n");
    std::fflush(stderr);
    auto platoonStorage = std::make_unique<InteractionManager>();
    auto &platoon = *platoonStorage;
    auto gunner = doomPlatoon(platoon, "Chaingunner");
    platoon.add(gunner);
    std::array troops{
        InteractionDemon{"c", "Chaingunner", QRect(0, 0, 15, 15)},
        InteractionDemon{"s", "ShotgunGuy", QRect(30, 0, 15, 15)},
        InteractionDemon{"z", "Zombieman", QRect(45, 0, 15, 15), false, false}};
    InteractionContext formation{troops, {}, {}, QPoint(120, 40)};
    platoon.tick(formation, .01, true, false, 3, allowed);
    check(platoon.activeCount() == 0);
    troops[2].available = true;
    platoon.tick(formation, .01, true, false, 3, allowed);
    platoon.tick(formation, .01, true, false, 3, allowed);
    check(platoon.particles.front().kind == InteractionParticle::Kind::Ray &&
          platoon.particles.front().remaining > 0.);

    std::fprintf(stderr, "interactions: stealth\n");
    std::fflush(stderr);
    auto stealthStorage = std::make_unique<InteractionManager>();
    auto &stealth = *stealthStorage;
    auto snake = solidSnakeInteraction(stealth);
    stealth.add(snake);
    std::array hiding{InteractionDemon{"snake", "SolidSnake", QRect(20, 20, 15, 15)}};
    InteractionContext boxes{hiding, {}, {}, QPoint(25, 25)};
    stealth.tick(boxes, 0., true, false, 3, allowed);
    stealth.tick(boxes, .1, true, false, 3, allowed);
    check(stealth.particles[0].kind == InteractionParticle::Kind::Crate &&
          stealth.particles[1].kind == InteractionParticle::Kind::Alert);
    stealth.tick(boxes, .1, true, true, 3, allowed);
    check(!stealth.isActive("snake") && stealth.particles[0].remaining == 0.);

    std::fprintf(stderr, "interactions: mushroom\n");
    std::fflush(stderr);
    auto mushroomStorage = std::make_unique<InteractionManager>();
    auto &mushroom = *mushroomStorage;
    auto mario = marioInteraction(mushroom, "Mario");
    mushroom.add(mario);
    std::array plumber{InteractionDemon{"m", "Mario", QRect(20, 20, 20, 50)}};
    InteractionContext growth{plumber, {}, {}, QPoint(25, 25)};
    int growthEffects = 0;
    growth.applyEffect = [&](const auto &effect) {
        check(effect.type == InteractionEffect::Grow && effect.duration == 4.);
        ++growthEffects;
    };
    mushroom.tick(growth, 0., true, false, 3, allowed);
    mushroom.tick(growth, .1, true, false, 3, allowed);
    mushroom.tick(growth, .1, true, false, 3, allowed);
    check(growthEffects == 1);

    std::fprintf(stderr, "interactions: mining\n");
    std::fflush(stderr);
    auto miningStorage = std::make_unique<InteractionManager>();
    auto &mining = *miningStorage;
    auto steve = steveInteraction(mining);
    mining.add(steve);
    std::array builders{
        InteractionDemon{"s", "Steve", QRect(20, 20, 20, 50)},
        InteractionDemon{"a", "Pixie", QRect(50, 20, 16, 20)}};
    InteractionContext buildWall{builders, {}, {}, QPoint(25, 25)};
    buildWall.cursorIdle = 1.5;
    buildWall.randomInclusive = [](int lower, int) { return lower; };
    mining.tick(buildWall, 0., true, false, 3, allowed);
    mining.tick(buildWall, 1.2, true, false, 3, allowed);
    check(std::count_if(mining.particles.begin(), mining.particles.end(), [](const auto &particle) {
        return particle.kind == InteractionParticle::Kind::Crate && particle.remaining > 0.;
    }) == 6);

    std::fprintf(stderr, "interactions: rescue\n");
    std::fflush(stderr);
    auto rescueStorage = std::make_unique<InteractionManager>();
    auto &rescue = *rescueStorage;
    auto marioRescue = rescueInteraction(rescue);
    rescue.add(marioRescue);
    std::array rescueActors{
        InteractionDemon{"m", "Mario", QRect(60, 0, 20, 20)},
        InteractionDemon{"unrelated", "Zelda", QRect(65, 0, 20, 20)},
        InteractionDemon{"captured", "Zelda", QRect(100, 0, 20, 20)}};
    InteractionContext rescueContext{rescueActors};
    QString rescued;
    rescueContext.applyEffect = [&](const EffectRequest &effect) { rescued = effect.target; };
    rescue.publish({InteractionEventType::Capture, "bowser", "captured"});
    rescue.tick(rescueContext, .1, true, false, 3, allowed);
    rescue.tick(rescueContext, .5, true, false, 3, allowed);
    check(rescued == "captured");

    auto disguise = disguiseInteraction(rescue, "Zelda");
    rescueContext.applyEffect = [&](const EffectRequest &effect) {
        check(effect.type == InteractionEffect::Disguise && effect.variant == "Sheik" && effect.duration == 4.);
        rescued = effect.target;
    };
    disguise.update(rescueContext, rescueActors[1], InteractionPhase::Armed, .1);
    check(rescued == "unrelated");

    std::fprintf(stderr, "interactions: reflected\n");
    std::fflush(stderr);
    auto reflectedStorage = std::make_unique<InteractionManager>();
    auto &reflected = *reflectedStorage;
    std::array ghasts{InteractionDemon{"g", "Ghast", QRect(0, 0, 20, 20)}};
    InteractionContext rebound{ghasts};
    int ghastDamage = 0;
    rebound.applyEffect = [&](const EffectRequest &effect) {
        check(effect.type == InteractionEffect::Damage && effect.target == "g");
        ghastDamage += effect.maximum;
    };
    check(reflected.launch({"g", {}, QPointF(35, 10), QPointF(280, 0), 1., 38, 0,
                            0xffff792b, false, InteractionProjectile::Element::Fire, true}));
    check(!reflected.reflectAt(QPoint(35, 40)));
    reflected.tick(rebound, .05, true, false, 2, allowed);
    check(reflected.reflectAt(QPoint(49, 10)));
    check(!reflected.reflectAt(QPoint(49, 10)));
    reflected.tick(rebound, .2, true, false, 2, allowed);
    check(ghastDamage == 38);

    std::fprintf(stderr, "interactions: splitting\n");
    std::fflush(stderr);
    auto splittingStorage = std::make_unique<InteractionManager>();
    auto &splitting = *splittingStorage;
    auto split = slimeSplit(splitting, "Slime");
    splitting.add(split);
    std::array cubes{InteractionDemon{"s", "Slime", QRect(40, 40, 30, 30)}};
    InteractionContext divide{cubes};
    splitting.publish({InteractionEventType::Click, "s", "s"});
    splitting.tick(divide, 0., true, false, 2, allowed);
    splitting.tick(divide, .016, true, false, 2, allowed);
    splitting.tick(divide, .02, true, false, 2, allowed);
    check(splitting.particles[0].kind == InteractionParticle::Kind::SplitCube);
    check(splitting.particles[0].size == 15);
    splitting.tick(divide, .016, false, false, 2, allowed);
    check(!splitting.isActive("s") && splitting.particles[0].remaining == 0.);

    std::fprintf(stderr, "interactions: teleport\n");
    std::fflush(stderr);
    auto teleportStorage = std::make_unique<InteractionManager>();
    auto &teleport = *teleportStorage;
    auto enderman = endermanInteraction(teleport);
    std::array travelers{
        InteractionDemon{"e", "Enderman", QRect(40, 40, 20, 30)},
        InteractionDemon{"p", "Pixie", QRect(70, 45, 12, 12)},
        InteractionDemon{"d", "Pixie", QRect(62, 45, 12, 12), true}};
    const std::array workAreas{QRect(0, 0, 110, 100)};
    InteractionContext trip{travelers, workAreas, workAreas, QPoint(-1, -1)};
    trip.randomInclusive = [](int, int upper) { return upper; };
    std::vector<EffectRequest> teleports;
    trip.applyEffect = [&](const auto &effect) { teleports.push_back(effect); };
    enderman.update(trip, travelers[0], InteractionPhase::Armed, .016);
    check(teleports.size() == 2 && teleports[0].target == "e" && teleports[1].target == "p");
    check(teleports[0].type == InteractionEffect::Teleport);
    check(teleports[1].type == InteractionEffect::Carried && teleports[1].duration > 0.);
    check(teleports[1].variant == "enderman:e");
    check(workAreas[0].contains(travelers[0].body.translated(teleports[0].position)));


    teleports.clear();
    travelers[1].available = false;
    check(enderman.canTrigger(trip, travelers[0]));
    enderman.update(trip, travelers[0], InteractionPhase::Armed, .016);
    check(teleports.size() == 1 && teleports[0].target == "e");

    std::fprintf(stderr, "interactions: snow\n");
    std::fflush(stderr);
    auto snowStorage = std::make_unique<InteractionManager>();
    auto &snow = *snowStorage;
    auto flurry = snowmanInteraction(snow);
    const std::array snowman{InteractionDemon{"snow", "Snowman", QRect(40, 40, 20, 30)}};
    const std::array snowDesktop{QRect(0, 0, 240, 160)};
    InteractionContext winter{snowman, snowDesktop, snowDesktop, QPoint(55, 50)};
    winter.randomInclusive = [](int minimum, int) { return minimum; };
    winter.applyEffect = [](const auto &) { std::abort(); };
    check(!flurry.canTrigger(winter, snowman.front()));
    winter.cursorIdle = 2.;
    check(flurry.canTrigger(winter, snowman.front()));
    flurry.update(winter, snowman.front(), InteractionPhase::Armed, .016);
    check(std::count_if(snow.particles.begin(), snow.particles.end(), [&](const auto &p) {
        return p.kind == InteractionParticle::Kind::Snow &&
            snowDesktop.front().contains(p.position.toPoint()) && p.position.y() >= 94;
    }) == 36);


    std::fprintf(stderr, "interactions: pressure\n");
    std::fflush(stderr);
    auto pressureStorage = std::make_unique<InteractionManager>();
    auto &pressure = *pressureStorage;
    auto menace = intimidate(pressure, "Cyberdemon");
    std::array nearby{
        InteractionDemon{"big","Cyberdemon",QRect(0,0,80,100)},
        InteractionDemon{"small","Pixie",QRect(95,40,15,25)}};
    InteractionContext proximity{nearby};
    int slows = 0;
    proximity.applyEffect = [&](const auto &effect) {
        check(effect.target == "small" && effect.type == InteractionEffect::Slow && effect.duration == .3);
        ++slows;
    };
    menace.start(proximity,nearby[0]);
    menace.update(proximity,nearby[0],InteractionPhase::Running,.1);
    check(slows == 1 && pressure.particles.front().sprite.id == "sweat");
    menace.update(proximity,nearby[0],InteractionPhase::Running,.1);
    check(slows == 2);
    nearby[1].body.translate(500,0);
    menace.update(proximity,nearby[0],InteractionPhase::Running,.1);
    check(slows == 2);

    std::fprintf(stderr, "interactions: capacity\n");
    std::fflush(stderr);
    auto capacityStorage = std::make_unique<InteractionManager>();
    auto &capacity = *capacityStorage;
    for (qsizetype i = 0; i <= qsizetype(capacity.particles.size()); ++i)
        check(capacity.spawn({InteractionParticle::Kind::Spark,QPointF(i,0),{},1.}));
    check(capacity.particles.front().position.x() == double(capacity.particles.size()));
    // Preserve particle pool ordering, expiry and reuse across VFX refactors.
    capacity.cancelAll(InteractionCancel::Disabled);
    check(!capacity.spawn({InteractionParticle::Kind::Spark, {}, {}, 0.}));
    check(capacity.spawn({InteractionParticle::Kind::Spark, QPointF(10,20), QPointF(4,-8), .5}));
    InteractionContext particleContext{};
    capacity.tick(particleContext, .25, true, false, 2, allowed);
    check(capacity.particles.front().position == QPointF(11,18));
    check(capacity.particles.front().remaining == .25 && capacity.particles.front().age == .25);
    capacity.tick(particleContext, .25, true, false, 2, allowed);
    check(capacity.particles.front().remaining == 0.);
    check(capacity.spawn({InteractionParticle::Kind::Snow, QPointF(3,7), {}, 1.}));
    check(capacity.particles.front().kind == InteractionParticle::Kind::Snow);
    check(capacity.particles.front().age == 0. && capacity.particles.front().position == QPointF(3,7));


    std::fprintf(stderr, "interactions: kickManager\n");
    std::fflush(stderr);
    auto kickManagerStorage = std::make_unique<InteractionManager>();
    auto &kickManager = *kickManagerStorage;
    SandbagInteraction kick(kickManager);
    std::array bags{InteractionDemon{"bag", "Sandbag", QRect(160, 360, 30, 40)}};
    const std::array kickArea{QRect(0, 0, 700, 400)};
    InteractionContext kickContext{bags,kickArea,kickArea,QPoint(161,380)};
    bool reacted = false;
    int floorContacts = 0;
    bool previouslyOnFloor = true;
    kickContext.applyEffect = [&](const EffectRequest &effect) {
        if (effect.type == InteractionEffect::PlayAttack) {
            reacted = effect.variant == "hurt";
            return;
        }
        bags[0].body.translate(effect.position);
        const bool onFloor = bags[0].body.bottom() == kickArea.front().bottom();
        floorContacts += onFloor && !previouslyOnFloor;
        previouslyOnFloor = onFloor;
        check(kickArea.front().contains(bags[0].body));
    };
    kick.start(kickContext,bags[0]);
    check(kick.update(kickContext,bags[0],InteractionPhase::Armed,.016) == InteractionPhase::Running);
    check(reacted && bags[0].body.x() > 160 && bags[0].body.y() < 360);
    const std::array kickAgain{InteractionEvent{InteractionEventType::Click, "bag", "bag"}};
    check(bags[0].body.bottom() < kickArea.front().bottom());
    for (int i = 0; i < 120; ++i) {
        const bool clicked = i % 12 == 0;
        const auto center = bags[0].body.center();
        if (clicked)
            kickContext.events = kickAgain;
        check(kick.update(kickContext,bags[0],InteractionPhase::Running,.016) == InteractionPhase::Running);
        if (clicked && i < 24) {
            check(bags[0].body.center().y() < center.y());
            check((bags[0].body.center().x() - center.x()) * (i == 0 ? -1 : 1) > 0);
        }
        kickContext.events = {};
        check(bags[0].body.bottom() < kickArea.front().bottom());
    }
    check(floorContacts == 0);
    auto state = InteractionPhase::Running;
    for (int i = 0; i < 200 && state == InteractionPhase::Running; ++i)
        state = kick.update(kickContext,bags[0],InteractionPhase::Running,.016);
    check(state == InteractionPhase::Cooldown && floorContacts > 0 &&
          bags[0].body.bottom() == kickArea.front().bottom());
    kick.cancel("bag",InteractionCancel::Drag);
    check(kick.update(kickContext,bags[0],InteractionPhase::Running,.016) == InteractionPhase::Cooldown);

}
