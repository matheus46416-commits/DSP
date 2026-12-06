#pragma once
#include "../InteractionManager.h"
#include <QMap>

namespace dsp {
class ArchVileInteraction final : public DemonInteraction {
    struct Revival { QString target; double remaining = 2.5; };
    QMap<QString, Revival> pending;
public:
    ArchVileInteraction() {
        id = characterId = "ArchVile";
        cooldownMs = 12000;
        priority = 90;
    }
    bool canTrigger(const InteractionContext &ctx, const InteractionDemon &d) const override {
        return interactionTrigger::event(InteractionEventType::Explosion)(ctx, d);
    }
    void start(const InteractionContext &ctx, const InteractionDemon &actor) override {
        for (const auto &event : ctx.events)
            if (event.type == InteractionEventType::Explosion) {
                pending.insert(actor.id, Revival{event.actor});
                break;
            }
    }
    InteractionPhase update(const InteractionContext &ctx, const InteractionDemon &actor,
                            InteractionPhase, double dt) override {
        auto it = pending.find(actor.id);
        if (it == pending.end())
            return InteractionPhase::Cooldown;
        it->remaining -= dt;
        if (it->remaining > 0)
            return InteractionPhase::Running;
        ctx.applyEffect({InteractionEffect::Revive, it->target});
        return InteractionPhase::Cooldown;
    }
    void end(const QString &actor) override { pending.remove(actor); }
    void cancel(const QString &actor, InteractionCancel) override { end(actor); }
};
}
