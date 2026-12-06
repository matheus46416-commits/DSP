#pragma once
#include "Motion.h"
namespace dsp {
inline MotionInteraction jackOLanternInteraction(InteractionManager &manager) {
    return {"JackOLantern", 9200, 3.4, interactionTrigger::cursorNear(80),
        [](const auto &, const auto &actor) { return &actor; },
        [&manager](const auto &ctx, const auto &actor, const auto &, double before, double now) {
            moveTowards(ctx, actor, ctx.cursor - QPoint(0, 30), (now - before) * 125.);
            if (int(now * 10) != int(before * 10))
                manager.spawn({InteractionParticle::Kind::Aura, actor.body.center(),
                               QPointF(0, -22), .53, 0xffffc45a});
        }};
}
}
