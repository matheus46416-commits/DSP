#pragma once
#include "Motion.h"
namespace dsp {
inline MotionInteraction morganaInteraction(InteractionManager &manager) {
    return {"Morgana", 10500, .8, interactionTrigger::cursorNear(60),
        [](const auto &, const auto &actor) { return &actor; },
        [&manager](const auto &ctx, const auto &actor, const auto &, double before, double now) {
            const auto center = actor.body.center();
            const int side = ctx.cursor.x() < center.x() ? -1 : 1;
            moveTowards(ctx, actor, center + QPoint(side * 70, now < .33 ? -80 : 70), (now - before) * 126.);
            if (before == 0.)
                manager.spawn({InteractionParticle::Kind::Bubble, center, QPointF(0, -42), .48, 0xfff3ebcd});
        }};
}
}
