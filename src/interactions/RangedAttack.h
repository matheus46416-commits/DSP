#pragma once
#include "ImmediateInteraction.h"
#include <cmath>

namespace dsp {
inline ImmediateInteraction rangedAttack(InteractionManager &manager, QString species, int damage,
                                           int shots, int radius, bool homing, unsigned color,
                                           bool doomOnly = false, double cooldown = 5500.) {
    const auto select = [doomOnly](const InteractionContext &ctx, const InteractionDemon &actor) {
        const InteractionDemon *best = nullptr;
        int distance = 0;
        for (const auto &target : ctx.demons) {
            if (!target.available || target.id == actor.id || target.body.isEmpty() ||
                (doomOnly && !target.doom) ||
                target.body.top() > actor.body.bottom() || target.body.bottom() < actor.body.top())
                continue;
            const int candidate = (target.body.center() - actor.body.center()).manhattanLength();
            if (!best || candidate < distance) {
                distance = candidate;
                best = &target;
            }
        }
        return best;
    };
    return {std::move(species), cooldown,
        [select](const InteractionContext &ctx, const InteractionDemon &actor) { return select(ctx, actor) != nullptr; },
        [&manager, select, damage, shots, radius, homing, color](const InteractionContext &ctx, const InteractionDemon &actor) {
            const auto *target = select(ctx, actor);
            if (!target)
                return;
            for (int shot = 0; shot < shots; ++shot) {
                const QPointF origin = actor.body.center() + QPoint(0, shot * 6);
                const QPointF delta = target->body.center() - origin;
                const double length = std::max(1., std::hypot(delta.x(), delta.y()));
                manager.launch({actor.id, target->id, origin, delta * (390. / length),
                                5., damage, radius, color, homing});
            }
        }};
}
}
