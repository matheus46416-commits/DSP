#pragma once
#include "../InteractionManager.h"
#include <QMap>
#include <QSet>

namespace dsp {
class PikachuInteraction final : public DemonInteraction {
    QMap<QString, double> charge;
    InteractionManager &manager;
public:
    explicit PikachuInteraction(InteractionManager &manager) : manager(manager) {
        id = characterId = "Pikachu";
        cooldownMs = 10000;
    }
    bool canTrigger(const InteractionContext &ctx, const InteractionDemon &actor) const override {
        return interactionTrigger::cursorNear(48)(ctx, actor) && interactionTrigger::count(2)(ctx, actor);
    }
    void start(const InteractionContext &, const InteractionDemon &actor) override { charge[actor.id] = 0.; }
    InteractionPhase update(const InteractionContext &ctx, const InteractionDemon &actor,
                            InteractionPhase, double dt) override {
        if (!canTrigger(ctx, actor))
            return InteractionPhase::Cooldown;
        auto &elapsed = charge[actor.id];
        elapsed += dt;
        if (elapsed < 1.1)
            return InteractionPhase::Running;
        auto from = actor.body.center();
        QSet<QString> struck{actor.id};
        for (int hop = 0; hop < 4; ++hop) {
            const InteractionDemon *nearest = nullptr;
            int range = 181;
            for (const auto &target : ctx.demons) {
                if (!target.available || struck.contains(target.id))
                    continue;
                const int gap = (target.body.center() - from).manhattanLength();
                if (gap < range) {
                    range = gap;
                    nearest = &target;
                }
            }
            if (!nearest)
                break;
            const QPointF origin = from;
            const QPointF delta = nearest->body.center() - from;
            for (int i = 0; i < 10; ++i)
                manager.spawn({InteractionParticle::Kind::Ray, origin + delta * (i / 9.) +
                               QPointF(0, i % 2 ? 4 : -4), {}, .32, 0xffffdf52});
            struck.insert(nearest->id);
            ctx.applyEffect({InteractionEffect::Damage, nearest->id, 26 - hop * 4, 26 - hop * 4, 0., {}, false, "zio"});
            from = nearest->body.center();
        }
        return InteractionPhase::Cooldown;
    }
    void end(const QString &actor) override { charge.remove(actor); }
    void cancel(const QString &actor, InteractionCancel) override { end(actor); }
};
}
