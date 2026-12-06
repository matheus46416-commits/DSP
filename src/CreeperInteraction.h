#pragma once
#include "InteractionManager.h"
#include <QMap>

namespace dsp {
class CreeperInteraction final : public DemonInteraction {
    QMap<QString, double> elapsedByActor;
public:
    std::function<bool(const QString &, QPoint)> touchesCursor;
    std::function<void(const QString &, bool, float)> pose;
    std::function<void(const InteractionContext &, const InteractionDemon &)> explode;
    CreeperInteraction() {
        id = characterId = "Creeper";
        priority = 100;
        maxConcurrent = 3;
        cooldownMs = 0;
        cancelOnDrag = false;
    }
    bool canTrigger(const InteractionContext &ctx, const InteractionDemon &d) const override {
        return touchesCursor && touchesCursor(d.id, ctx.cursor);
    }
    void start(const InteractionContext &, const InteractionDemon &d) override {
        elapsedByActor[d.id] = 0;
    }
    InteractionPhase update(const InteractionContext &ctx, const InteractionDemon &d,
                            InteractionPhase, double dt) override {
        auto &elapsed = elapsedByActor[d.id];
        elapsed += dt;
        if (elapsed >= 3.65) {
            if (explode)
                explode(ctx, d);
            return InteractionPhase::Cooldown;
        }
        if (pose)
            pose(d.id, int(elapsed / .125) % 2 != 0,
                 1.F + .5F * float(std::clamp((elapsed - 3.) / .65, 0., 1.)));
        return elapsed < 3. ? InteractionPhase::Running : InteractionPhase::Finishing;
    }
    void end(const QString &actor) override {
        elapsedByActor.remove(actor);
        if (pose)
            pose(actor, false, 1.F);
    }
    void cancel(const QString &actor, InteractionCancel) override { end(actor); }
    bool charging(const QString &actor) const { return elapsedByActor.contains(actor); }
    bool anyCharging() const { return !elapsedByActor.isEmpty(); }
};
}
