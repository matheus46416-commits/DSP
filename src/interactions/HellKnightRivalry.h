#pragma once
#include "../InteractionManager.h"
#include <QMap>

namespace dsp {
class HellKnightRivalry final : public DemonInteraction {
    struct Duel {
        QString rival;
        double remaining = .25;
        int strikes = 0;
    };
    QMap<QString, Duel> duels;
    InteractionManager &manager;

    static const InteractionDemon *rivalFor(const InteractionContext &ctx, const InteractionDemon &actor) {
        const auto rival = std::find_if(ctx.demons.begin(), ctx.demons.end(), [&](const auto &d) {
            return d.available && !d.dragging && d.species == "BaronOfHell" &&
                   std::any_of(ctx.events.begin(), ctx.events.end(), [&](const auto &event) {
                       return event.type == InteractionEventType::Damage && event.area &&
                              (event.target == actor.id || event.target == d.id);
                   });
        });
        return rival == ctx.demons.end() ? nullptr : &*rival;
    }
public:
    explicit HellKnightRivalry(InteractionManager &manager) : manager(manager) {
        id = "HellKnight.BaronRivalry";
        characterId = "HellKnight";
        cooldownMs = 11000;
        priority = 25;
    }
    bool canTrigger(const InteractionContext &ctx, const InteractionDemon &actor) const override {
        return rivalFor(ctx, actor) != nullptr;
    }
    void start(const InteractionContext &ctx, const InteractionDemon &actor) override {
        if (const auto *rival = rivalFor(ctx, actor))
            duels.insert(actor.id, Duel{rival->id});
    }
    InteractionPhase update(const InteractionContext &ctx, const InteractionDemon &actor,
                            InteractionPhase, double dt) override {
        auto duel = duels.find(actor.id);
        if (duel == duels.end())
            return InteractionPhase::Cooldown;
        const auto *rival = ctx.find(duel->rival);
        if (!rival || !rival->available || rival->dragging)
            return InteractionPhase::Cooldown;
        duel->remaining -= dt;
        if (duel->remaining > 0.)
            return InteractionPhase::Running;
        const auto &target = duel->strikes % 2 == 0 ? *rival : actor;
        ctx.applyEffect({InteractionEffect::Damage, target.id, 4, 8, 0., {}, false, "hades blast"});
        manager.spawn({InteractionParticle::Kind::Shockwave, target.body.center(),
                       QPointF(0, -22), .35, 0xffff9a81});
        duel->remaining = .5;
        return ++duel->strikes >= 5 ? InteractionPhase::Cooldown : InteractionPhase::Running;
    }
    void end(const QString &actor) override { duels.remove(actor); }
    void cancel(const QString &actor, InteractionCancel) override { end(actor); }
};
}
