#pragma once
#include "../InteractionManager.h"
#include <QMap>

namespace dsp {
class MotionInteraction final : public DemonInteraction {
public:
    using Select = std::function<const InteractionDemon *(const InteractionContext &, const InteractionDemon &)>;
    using Frame = std::function<void(const InteractionContext &, const InteractionDemon &, const InteractionDemon &, double, double)>;
private:
    struct Motion { QString target; double elapsed = 0.; };
    QMap<QString, Motion> motions;
    InteractionTrigger trigger;
    Select select;
    Frame frame;
    double duration;
    InteractionTrigger continueWhile;
    double requiredUntil;
    bool tracksHeld;
public:
    MotionInteraction(QString species, double cooldown, double duration, InteractionTrigger trigger,
                      Select select, Frame frame, InteractionTrigger continueWhile = {},
                      double requiredUntil = 0., bool tracksHeld = false)
        : trigger(std::move(trigger)), select(std::move(select)), frame(std::move(frame)), duration(duration),
          continueWhile(std::move(continueWhile)), requiredUntil(requiredUntil), tracksHeld(tracksHeld) {
        id = characterId = std::move(species);
        cooldownMs = cooldown;
    }
    bool canTrigger(const InteractionContext &ctx, const InteractionDemon &actor) const override {
        return trigger(ctx, actor) && select(ctx, actor);
    }
    void start(const InteractionContext &ctx, const InteractionDemon &actor) override {
        if (const auto *target = select(ctx, actor))
            motions.insert(actor.id, Motion{target->id});
    }
    InteractionPhase update(const InteractionContext &ctx, const InteractionDemon &actor,
                            InteractionPhase, double dt) override {
        auto motion = motions.find(actor.id);
        if (motion == motions.end())
            return InteractionPhase::Cooldown;
        const auto *target = ctx.find(motion->target);
        if (!target || (!target->available && !(tracksHeld && target->held)) || target->dragging)
            return InteractionPhase::Cooldown;
        const double before = motion->elapsed;
        if (continueWhile && before < requiredUntil && !continueWhile(ctx, actor))
            return InteractionPhase::Idle;
        motion->elapsed = std::min(duration, before + dt);
        frame(ctx, actor, *target, before, motion->elapsed);
        return motion->elapsed >= duration ? InteractionPhase::Cooldown : InteractionPhase::Running;
    }
    void end(const QString &actor) override { motions.remove(actor); }
    void cancel(const QString &actor, InteractionCancel) override { end(actor); }
};

inline MotionInteraction::Select nearestDemon(int radius, bool sameHeight = false) {
    return [radius, sameHeight](const InteractionContext &ctx, const InteractionDemon &actor) {
        const InteractionDemon *result = nullptr;
        int best = radius + 1;
        for (const auto &candidate : ctx.demons) {
            if (!candidate.available || candidate.dragging || candidate.id == actor.id ||
                candidate.body.isEmpty() || (sameHeight && (candidate.body.top() > actor.body.bottom() ||
                candidate.body.bottom() < actor.body.top())))
                continue;
            const int distance = (candidate.body.center() - actor.body.center()).manhattanLength();
            if (distance < best) {
                best = distance;
                result = &candidate;
            }
        }
        return result;
    };
}

inline void moveTowards(const InteractionContext &ctx, const InteractionDemon &d,
                        QPoint destination, double pixels) {
    const QPoint delta = destination - d.body.center();
    const int distance = delta.manhattanLength();
    if (distance > 0 && pixels > 0.)
        ctx.applyEffect({InteractionEffect::Teleport, d.id, 0, 0, 0.,
                         delta * std::min(1., pixels / distance)});
}
}
