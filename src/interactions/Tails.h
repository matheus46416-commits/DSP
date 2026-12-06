#pragma once
#include "Motion.h"
namespace dsp {
inline MotionInteraction tailsInteraction(InteractionManager &manager) {
    return {"Tails", 11000, 2.5, interactionTrigger::cursorNear(65),
        [](const auto &ctx, const auto &actor) -> const InteractionDemon * {
            const auto *target = nearestDemon(120)(ctx, actor);
            return target && target->body.width() <= 100 && target->body.height() <= 140 ? target : nullptr;
        },
        [&manager](const auto &ctx, const auto &actor, const auto &target, double before, double now) {
            const auto center = actor.body.center();
            const auto dt = now - before;
            moveTowards(ctx, actor, center + QPoint(110, now < 1.35 ? -90 : 40), dt * 160.);
            moveTowards(ctx, target, center + QPoint(0, 38), dt * 190.);
            if (int(now * 10) != int(before * 10))
                manager.spawn({InteractionParticle::Kind::Trail, center, QPointF(0, 35), .35, 0xffffcb70});
        }};
}
}
