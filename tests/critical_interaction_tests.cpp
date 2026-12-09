#include "CreeperInteraction.h"
#include "interactions/Enderman.h"
#include "interactions/Ghast.h"
#include "interactions/MasterHand.h"
#include "interactions/Thor.h"
#include <cstdio>
#include <cstdlib>
#include <source_location>
using namespace dsp;
static void check(bool ok, std::source_location at = std::source_location::current()) {
    if (!ok) { std::fprintf(stderr, "critical interaction regression: line %u\n", at.line()); std::abort(); }
}
struct Trace {
    InteractionManager manager;
    InteractionContext ctx{};
    std::vector<InteractionEventType> events;
    std::vector<EffectRequest> effects;
    std::array<QRect,1> areas{QRect(0,0,800,600)};
    Trace() {
        ctx.workAreas = areas;
        ctx.randomInclusive = [](int low, int) { return low; };
        ctx.applyEffect = [this](const auto &e) { effects.push_back(e); };
        auto record = [this](const auto &e) { events.push_back(e.type); };
        manager.onInteractionStart = record;
        manager.onInteractionEnd = record;
        manager.onInteractionCancel = record;
    }
    void tick(double dt = 0, bool battle = false, bool enabled = true, int limit = 1) {
        manager.tick(ctx, dt, enabled, battle, limit, [](const QString &) { return true; });
    }
    int shots() const { return int(std::count_if(manager.projectiles.begin(),manager.projectiles.end(),[](const auto &p){return p.remaining>0;})); }
    int particles() const { return int(std::count_if(manager.particles.begin(),manager.particles.end(),[](const auto &p){return p.remaining>0;})); }
};
static void creeperTrace() {
    Trace t; CreeperInteraction rule; t.manager.add(rule);
    std::array actors{InteractionDemon{"c","Creeper",QRect(10,10,20,20)}};
    t.ctx.demons=actors;
    bool touching=true; int bursts=0; float scale=0; bool flash=true;
    rule.touchesCursor=[&](const auto &, auto){return touching;};
    rule.explode=[&](const auto &, const auto &){++bursts;};
    rule.pose=[&](const auto &, bool f,float s){flash=f;scale=s;};
    t.tick(); t.tick(3.2); check(rule.charging("c") && scale>1 && bursts==0);
    t.tick(0,true); check(!rule.anyCharging() && !flash && scale==1 && bursts==0);
    check(t.events == std::vector<InteractionEventType>{InteractionEventType::Started,InteractionEventType::Cancelled});
    t.tick(0,true); t.tick(); check(rule.charging("c"));
    t.ctx.demons={}; t.tick(); check(!rule.anyCharging() && bursts==0);
    t.ctx.demons=actors; t.tick(); touching=false; t.tick(3.6); check(bursts==0);
    t.tick(.06); check(bursts==1 && !rule.anyCharging());
    check(t.events.back()==InteractionEventType::Ended);
}
static void endermanTrace() {
    Trace t; auto rule=endermanInteraction(t.manager); t.manager.add(rule);
    std::array actors{InteractionDemon{"e","Enderman",QRect(40,40,20,30)},InteractionDemon{"p","Pixie",QRect(65,40,20,20)}};
    t.ctx.demons=actors; t.tick(); t.tick(0,true); check(t.effects.empty());
    t.tick(5.49); check(!t.manager.isActive("e")); t.tick(.02); check(t.manager.isActive("e"));
    t.ctx.demons=std::span<const InteractionDemon>(actors.data(),1); t.tick();
    check(t.effects.size()==1 && t.effects[0].type==InteractionEffect::Teleport && t.effects[0].target=="e" && t.effects[0].position==QPoint(-40,-40));
    check(t.particles()==16); t.tick(0,true); check(t.particles()==0);
    t.ctx.demons=actors; t.effects.clear(); t.tick(5.51); t.tick();
    check(t.effects.size()==2 && t.effects[1].type==InteractionEffect::Carried && t.effects[1].target=="p" && t.effects[1].duration==.8 && t.effects[1].variant=="enderman:e");
}
static void ghastTrace() {
    Trace t; auto rule=ghastInteraction(t.manager); t.manager.add(rule);
    std::array actors{InteractionDemon{"g","Ghast",QRect(0,0,50,50)}};
    actors[0].mouth=QPoint(45,25); t.ctx.demons=actors;
    t.tick(); t.tick(.17); check(t.shots()==0 && t.effects.empty());
    t.tick(0,true); check(t.shots()==0 && t.events.back()==InteractionEventType::Cancelled);
    t.tick(10.51); t.tick(.17); check(t.shots()==0); t.tick(.02);
    check(t.shots()==1 && t.effects.size()==1 && t.effects[0].variant=="ghast-mouth");
    t.tick(.1); check(t.shots()==1 && t.effects.size()==1);
    t.tick(0,true); check(t.shots()==0 && t.particles()==0);
    t.tick(10.51); t.ctx.demons={}; t.tick(); check(!t.manager.isActive("g"));
    t.ctx.demons=actors; t.tick(); actors[0].mouth.reset(); t.tick(.2); check(t.shots()==0 && t.effects.size()==1);
}
static void handTrace() {
    Trace t; auto rule=masterHandInteraction(t.manager); t.manager.add(rule);
    std::array actors{InteractionDemon{"h","MasterHand",QRect(0,0,50,50)},InteractionDemon{"p","Pixie",QRect(100,100,20,20)}};
    t.ctx.demons=actors; t.tick(); t.tick(.1);
    check(t.effects.size()==1 && t.effects[0].type==InteractionEffect::Teleport && t.effects[0].target=="h");
    actors[0].body.moveCenter(actors[1].body.center()-QPoint(0,24)); t.effects.clear(); t.tick(.1);
    check(!t.effects.empty() && t.effects[0].type==InteractionEffect::Carried && t.effects[0].target=="p" && t.effects[0].duration==.12);
    actors[1].available=false; actors[1].held=true; t.effects.clear(); t.tick(.1);
    check(!t.effects.empty() && t.effects[0].type==InteractionEffect::Carried);
    t.effects.clear(); t.tick(2.4); check(!t.effects.empty() && t.effects[0].type==InteractionEffect::Carried && t.effects[0].duration==0);
    t.tick(0,true); check(!t.manager.isActive("h") && t.particles()==0);
    actors[1].available=true; actors[1].held=false; t.tick(45.01); check(t.manager.isActive("h"));
    t.ctx.demons=std::span<const InteractionDemon>(actors.data(),1); t.effects.clear(); t.tick(.1);
    check(t.effects.empty() && !t.manager.isActive("h") && t.events.back()==InteractionEventType::Ended);
    t.ctx.demons=actors; t.tick(45.01); t.tick(.1); check(!t.effects.empty() && t.effects[0].type==InteractionEffect::Carried);
    t.tick(0,false,false); check(!t.manager.isActive("h") && t.events.back()==InteractionEventType::Cancelled);
}
static void thorSelectionTrace() {
    Trace t;
    std::array<QRect,2> monitors{QRect(0,0,800,600), QRect(800,0,800,600)};
    t.ctx.monitors=monitors;
    std::array actors{InteractionDemon{"t","Thor",QRect(10,10,20,20)},
        InteractionDemon{"a","Creeper",QRect(820,10,20,20)},
        InteractionDemon{"b","Creeper",QRect(40,10,20,20)},
        InteractionDemon{"c","Creeper",QRect(60,10,20,20)}};
    t.ctx.demons=actors;
    check(selectThorTarget(t.ctx,actors[0])==&actors[2]);
    actors[2].charged=true;
    check(selectThorTarget(t.ctx,actors[0])==&actors[3]);
    actors[3].dragging=true;
    check(selectThorTarget(t.ctx,actors[0])==nullptr);
    actors[3].dragging=false; actors[3].available=false;
    check(selectThorTarget(t.ctx,actors[0])==nullptr);
    actors[3].available=true; actors[3].body=QRect();
    check(selectThorTarget(t.ctx,actors[0])==nullptr);
    actors[2].charged=false;
    ThorInteraction rule(t.manager);
    check(rule.canTrigger(t.ctx,actors[0]));
    rule.start(t.ctx,actors[0]);
    check(t.effects.size()==1 && t.effects[0].type==InteractionEffect::PlayAttack &&
          t.effects[0].variant=="special_attack");
    actors[0].animation="special_attack";
    ++actors[0].animationRevision;
    check(rule.update(t.ctx,actors[0],InteractionPhase::Running,.25)==InteractionPhase::Running);
    check(rule.update(t.ctx,actors[0],InteractionPhase::Running,10.)==InteractionPhase::Running);
    check(t.effects.size()==1 && t.particles()==0);
    actors[0].animation="idle";
    check(rule.update(t.ctx,actors[0],InteractionPhase::Running,.01)==InteractionPhase::Cooldown);
    check(t.effects.size()==2 && t.effects[1].type==InteractionEffect::Lightning &&
          t.effects[1].target=="b" && t.particles()==1);
    rule.update(t.ctx,actors[0],InteractionPhase::Running,.1);
    check(t.effects.size()==2);
    // A different revision (interruption) must not launch lightning.
    t.effects.clear();
    rule.start(t.ctx,actors[0]);
    actors[0].animation="hurt";
    actors[0].animationRevision+=2;
    check(rule.update(t.ctx,actors[0],InteractionPhase::Running,1.)==InteractionPhase::Cooldown);
    rule.end(actors[0].id);
    check(t.effects.size()==1 && t.particles()==1);
    // A rejected animation and a removed target also must not strike.
    actors[0].animation="idle"; t.effects.clear();
    rule.start(t.ctx,actors[0]);
    check(rule.update(t.ctx,actors[0],InteractionPhase::Running,.1)==InteractionPhase::Cooldown);
    rule.end(actors[0].id);
    check(t.effects.size()==1);
    rule.start(t.ctx,actors[0]);
    actors[0].animation="special_attack"; ++actors[0].animationRevision;
    actors[2].available=false;
    check(rule.update(t.ctx,actors[0],InteractionPhase::Running,.1)==InteractionPhase::Cooldown);
    rule.end(actors[0].id);
    check(t.effects.size()==2 && t.particles()==1);
}
int main(){thorSelectionTrace();creeperTrace();endermanTrace();ghastTrace();handTrace();std::puts("critical interaction traces passed");}
