#include <memory>
#include "interactions/ExternalRules.h"
#include "phase1_interaction_reference.h"
#include "phase2_frost_reference.h"
#include <cstdlib>
#include <cstdio>
#include <source_location>
using namespace dsp;
static void check(bool ok, std::source_location at = std::source_location::current()) {
    if (!ok) { std::fprintf(stderr, "rule migration mismatch: line %u\n", at.line()); std::abort(); }
}
struct Trace {
    std::vector<EffectRequest> effects;
    std::vector<std::pair<int,int>> randomCalls;
    std::vector<InteractionEventType> events;
    std::vector<QString> eventActors;
};
template<class Old, class New>
void compare(Old oldFactory, New newFactory, InteractionContext context) {
    auto ap=std::make_unique<InteractionManager>(), bp=std::make_unique<InteractionManager>();
    auto &a=*ap, &b=*bp;
    auto old = oldFactory(a), now = newFactory(b);
    check(old.id == now.id && old.characterId == now.characterId && old.priority == now.priority && old.cooldownMs == now.cooldownMs);
    a.add(old); b.add(now);
    Trace x,y;
    auto run = [&](InteractionManager &m, Trace &t, double dt, bool battle) {
        auto c = context;
        c.applyEffect = [&](const EffectRequest &e) { t.effects.push_back(e); };
        c.randomInclusive = [&](int lo,int hi) { t.randomCalls.emplace_back(lo,hi); return lo + int(t.randomCalls.size() % (hi-lo+1)); };
        m.onInteractionStart = [&](const InteractionEvent &e) { t.events.push_back(e.type); t.eventActors.push_back(e.actor); };
        m.onInteractionEnd = m.onInteractionStart;
        m.onInteractionCancel = m.onInteractionStart;
        m.tick(c,dt,true,battle,8,[](const QString &){return true;});
    };
    for (auto [dt,battle] : std::vector<std::pair<double,bool>>{{0,false},{0,false},{.1,false},{old.cooldownMs/1000.-.2,false},{.2,false},{0,false},{0,true},{0,false},{old.cooldownMs/1000.+1,false},{0,false}}) {
        run(a,x,dt,battle); run(b,y,dt,battle);
        check(a.activeCount()==b.activeCount() && x.events==y.events && x.eventActors==y.eventActors && x.randomCalls==y.randomCalls && x.effects.size()==y.effects.size());
        for (size_t i=0;i<x.effects.size();++i) {
            const auto &p=x.effects[i], &q=y.effects[i];
            check(p.type==q.type && p.target==q.target && p.minimum==q.minimum && p.maximum==q.maximum && p.duration==q.duration && p.position==q.position && p.area==q.area && p.variant==q.variant);
        }
        for (size_t i=0;i<a.particles.size();++i) {
            const auto &p=a.particles[i], &q=b.particles[i];
            check(p.kind==q.kind && p.position==q.position && p.velocity==q.velocity && p.remaining==q.remaining && p.color==q.color && p.size==q.size && p.age==q.age && p.order==q.order);
            const auto &u=p.sprite, &v=q.sprite;
            check(u.id==v.id && u.first==v.first && u.count==v.count && u.scale==v.scale &&
                  u.fps==v.fps && u.angle==v.angle && u.opacity==v.opacity && u.tint==v.tint &&
                  u.loop==v.loop && u.additive==v.additive && u.fade==v.fade && u.ending==v.ending);
        }
    }
}
static ImmediateInteraction external(InteractionManager &m, const QString &species) {
    // JackFrost2D was intentionally removed from the live catalog.
    // Preserve its original rule as a historical regression fixture only.
    const bool historical = species == "JackFrost2D";
    const QString path = QStringLiteral(JACKFROST_SOURCE_DIR) +
        (historical ? QStringLiteral("/tests/fixtures/JackFrost2D-rule.json")
                    : QStringLiteral("/catalog/characters/") + species + ".json");
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        std::fprintf(stderr, "Cannot open rule for %s: %s\n",
                     qPrintable(species), qPrintable(f.errorString()));
        std::abort();
    }
    const auto document = QJsonDocument::fromJson(f.readAll());
    check(document.isObject());
    const auto object = historical ? document.object() : document.object().value("externalInteraction").toObject();
    QString error;
    auto rule = parseExternalRule(QJsonDocument(object).toJson(), species, error);
    if (!rule) {
        std::fprintf(stderr, "Cannot parse rule for %s: %s\n", qPrintable(species), qPrintable(error));
        std::abort();
    }
    return composeRule(m,std::move(*rule));
}
int main() {
    std::array actors{InteractionDemon{"actor","Angel",{100,100,20,20}}, InteractionDemon{"left","Archangel",{75,100,20,20}}, InteractionDemon{"right","Metatron",{125,100,20,20}}, InteractionDemon{"drag","Pixie",{100,100,20,20},true}, InteractionDemon{"off","Pixie",{100,100,20,20},false,false}, InteractionDemon{"vertical","Pixie",{100,240,20,20}}, InteractionDemon{"far","Pixie",{500,500,20,20}}};
    std::array areas{QRect(0,0,800,600)};
    InteractionContext c{actors,{},areas,QPoint(110,110)};
    c.cursorIdle=2.;
    compare([](auto &m){return angelChoirLegacy(m,"Angel",123);},[](auto &m){return angelChoir(m,"Angel",123);},c);
    actors[0].species="Ofanim";
    compare(ofanimInteractionLegacy,ofanimInteraction,c);
    actors[0].species="Spectre";
    compare([](auto &m){return ghostInteractionLegacy(m,"Spectre",456);},[](auto &m){return ghostInteraction(m,"Spectre",456);},c);
    actors[0].species="Snowman";
    compare(snowmanInteractionLegacy,[](auto &m){return external(m,"Snowman");},c);
    c.workAreas={};
    compare(snowmanInteractionLegacy,[](auto &m){return external(m,"Snowman");},c);
    c.cursor=QPoint(900,900);
    compare(snowmanInteractionLegacy,[](auto &m){return external(m,"Snowman");},c);
    // Frost: exact tie, excluded targets, strict distance boundary, cursor fallback,
    // independent trigger geometry and intensity-dependent particle counts.
    for (const QString &species : {QString("JackFrost"), QString("JackFrost2D"), QString("BlackFrost")}) {
        const double seconds = species == "BlackFrost" ? 3. : 2.;
        const unsigned color = species == "BlackFrost" ? 0xff9e80ff : 0xffaff2ff;
        std::array frostActors{InteractionDemon{"actor",species,{100,100,20,20}},
            InteractionDemon{"left","Pixie",{75,100,20,20}},
            InteractionDemon{"right","Pixie",{125,100,20,20}},
            InteractionDemon{"drag","Pixie",{100,100,20,20},true},
            InteractionDemon{"off","Pixie",{100,100,20,20},false,false}};
        InteractionContext f{frostActors,{},areas,QPoint(110,110)};
        auto compareFrost = [&] {
            compare([&](auto &m){return frostInteractionLegacy(m,species,seconds,color);},
                    [&](auto &m){return external(m,species);},f);
        };
        compareFrost();
        std::swap(frostActors[1],frostActors[2]);
        compareFrost();
        frostActors[1].body.moveTo(199,100);
        frostActors[2].body.moveTo(200,100);
        compareFrost(); // 99 accepted, 100 excluded
        frostActors[1].body.moveTo(201,100);
        compareFrost(); // cursor fallback
        f.intensity = 0.; compareFrost();
        f.intensity = .5; compareFrost();
        f.intensity = 2.; compareFrost();
        f.cursor = QPoint(900,900);
        frostActors[3].available = false;
        compareFrost(); // no trigger
        frostActors[1].body.moveTo(150,100);
        compareFrost(); // nearby trigger only
        // Direct oracle: assert the legacy-equivalent result is non-vacuous.
        auto storage=std::make_unique<InteractionManager>(); auto &manager=*storage;
        auto rule = external(manager,species);
        std::vector<EffectRequest> effects;
        f.applyEffect = [&](const EffectRequest &e){ effects.push_back(e); };
        f.randomInclusive = [](int lo,int){ return lo; };
        f.intensity = .5;
        check(rule.canTrigger(f,frostActors[0]));
        check(rule.update(f,frostActors[0],InteractionPhase::Armed,0.) == InteractionPhase::Cooldown);
        check(effects.size()==1 && effects[0].target==frostActors[1].id &&
              effects[0].type==InteractionEffect::Freeze && effects[0].duration==seconds);
        check(manager.particles[0].sprite.id=="ice" && manager.particles[0].color==color &&
              manager.particles[0].position==QPointF(frostActors[1].body.center()));
        check(std::count_if(manager.particles.begin(),manager.particles.end(),[](const auto &p){return p.remaining>0;})==7);
        check(manager.particles[1].sprite.tint==color);
    }
}
