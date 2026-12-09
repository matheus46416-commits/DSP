#pragma once

#include "Motion.h"

namespace dsp {
inline const InteractionDemon *selectThorTarget(const InteractionContext &ctx,
                                                const InteractionDemon &actor) {
    for (const auto &target : ctx.demons) {
        if (target.species != "Creeper" || !target.available || target.charged ||
            target.dragging || target.body.isEmpty())
            continue;
        for (const QRect &screen : ctx.monitors) {
            if (screen.contains(actor.body.center()) && screen.contains(target.body.center()))
                return &target;
        }
    }
    return nullptr;
}

// Follow the actual AnimationController revision, not a guessed duration.
// An interrupted or rejected animation must never charge the target.
class ThorInteraction final : public DemonInteraction {
    struct Cast { QString target; quint64 revision; };
    QMap<QString, Cast> casts;
    InteractionManager &manager;
public:
    explicit ThorInteraction(InteractionManager &m) : manager(m) {
        id = characterId = "Thor"; cooldownMs = 1400;
    }
    bool canTrigger(const InteractionContext &ctx, const InteractionDemon &actor) const override {
        return actor.animation == "idle" && selectThorTarget(ctx,actor);
    }
    void start(const InteractionContext &ctx, const InteractionDemon &actor) override {
        if (const auto *target = selectThorTarget(ctx,actor)) {
            casts.insert(actor.id, Cast{target->id, actor.animationRevision + 1});
            EffectRequest request{InteractionEffect::PlayAttack, actor.id};
            request.variant = "special_attack";
            ctx.applyEffect(request);
        }
    }
    InteractionPhase update(const InteractionContext &ctx, const InteractionDemon &actor,
                            InteractionPhase, double) override {
        const auto cast = casts.constFind(actor.id);
        if (cast == casts.cend()) return InteractionPhase::Cooldown;
        const auto *target = ctx.find(cast->target);
        if (!target || !target->available || target->charged || target->dragging ||
            target->body.isEmpty() || actor.animationRevision != cast->revision)
            return InteractionPhase::Cooldown;
        if (actor.animation == "special_attack") return InteractionPhase::Running;
        if (actor.animation != "idle") return InteractionPhase::Cooldown;
        // The same revision has returned to idle: the special clip completed.
        const QPoint center = target->body.center();
        for (const auto &screen : ctx.monitors) {
            if (!screen.contains(actor.body.center()) || !screen.contains(center)) continue;
            if (manager.spawn({InteractionParticle::Kind::Lightning, center, {}, .64,
                               0xffffffff, center.y() - screen.top()}))
                ctx.applyEffect({InteractionEffect::Lightning,target->id});
            break;
        }
        casts.remove(actor.id);
        return InteractionPhase::Cooldown;
    }
    void end(const QString &actor) override { casts.remove(actor); }
    void cancel(const QString &actor, InteractionCancel) override { end(actor); }
    void reset() override { casts.clear(); }
};
}
