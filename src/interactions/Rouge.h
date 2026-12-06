#pragma once
#include "Motion.h"
namespace dsp {
inline MotionInteraction rougeInteraction(InteractionManager &manager) {
    return {"RougeTheBat", 10500, 2., interactionTrigger::cursorNear(65), nearestDemon(155),
        [&manager](const auto &, const auto &actor, const auto &target, double before, double now) {
            if (int(now * 12) == int(before * 12))
                return;
            const double outward = now < 1. ? now : 2. - now;
            const QPointF delta = actor.body.center() - target.body.center();
            manager.spawn({InteractionParticle::Kind::Spark, QPointF(target.body.center()) + delta * outward -
                           QPointF(0, 23), {}, .12, 0xffff98db});
        }};
}
}
