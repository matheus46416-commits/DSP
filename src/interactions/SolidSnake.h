#pragma once
#include "Motion.h"

namespace dsp {
inline MotionInteraction solidSnakeInteraction(InteractionManager &manager) {
    return {"SolidSnake", 8500, 2.8, interactionTrigger::cursorNear(45),
        [](const auto &, const auto &actor) { return &actor; },
        [&manager](const auto &ctx, const auto &actor, const auto &, double before, double now) {
            if (int(now * 10) == int(before * 10))
                return;
            manager.spawn({InteractionParticle::Kind::Crate, actor.body.center(), {}, .12, 0xffad8151});
            if (actor.body.contains(ctx.cursor))
                manager.spawn({InteractionParticle::Kind::Alert, actor.body.center() - QPoint(0, 40),
                               QPointF(0, -12), .18, 0xffff4848});
        }};
}
}
