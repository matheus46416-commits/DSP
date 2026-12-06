#pragma once
#include "../InteractionManager.h"
#include <QMap>
#include <cmath>

namespace dsp {
class WitherInteraction final : public DemonInteraction {
    InteractionManager &manager;
    QMap<QString, double> charging;
public:
    explicit WitherInteraction(InteractionManager &manager) : manager(manager) {
        id = characterId = "Wither";
        cooldownMs = 9000;
    }
    bool canTrigger(const InteractionContext &ctx, const InteractionDemon &actor) const override {
        return interactionTrigger::cursorNear(38)(ctx, actor) && interactionTrigger::count(2)(ctx, actor);
    }
    void start(const InteractionContext &, const InteractionDemon &actor) override {
        charging[actor.id] = 0.;
    }
    InteractionPhase update(const InteractionContext &ctx, const InteractionDemon &actor,
                            InteractionPhase, double dt) override {
        if (!canTrigger(ctx, actor))
            return InteractionPhase::Cooldown;
        auto &elapsed = charging[actor.id];
        elapsed += dt;
        if (elapsed < 2.3)
            return InteractionPhase::Running;
        int launched = 0;
        for (const auto &target : ctx.demons) {
            if (!target.available || target.id == actor.id)
                continue;
            const QPointF origin = actor.body.center();
            const QPointF delta = target.body.center() - origin;
            const double distance = std::max(1., std::hypot(delta.x(), delta.y()));
            if (manager.launch({actor.id, target.id, origin, delta * (255. / distance),
                                8., 24, 26, 0xffceb4ff, true}) && ++launched >= 3)
                break;
        }
        return InteractionPhase::Cooldown;
    }
    void end(const QString &actor) override { charging.remove(actor); }
    void cancel(const QString &actor, InteractionCancel) override { end(actor); }
};
}
