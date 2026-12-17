#pragma once
#include "Motion.h"

namespace dsp {
inline MotionInteraction cerberusInteraction(InteractionManager &manager) {
    return {"Cerberus", 8400, 1.25, interactionTrigger::cursorNear(85), nearestDemon(160),
        [&manager](const auto &ctx, const auto &actor, const auto &target, double before, double now) {
            if (before == 0.) {
                const QPoint head = actor.body.center() - QPoint(0, actor.body.height() / 3);
                for (int i = -1; i <= 1; ++i)
                    manager.spawn({InteractionParticle::Kind::Ray, head + QPoint(i * 15, 0),
                                   QPointF(i * 45, -20), .48, 0xfff4c495});
            }
            if (before < .7 && now >= .7 && actor.body.adjusted(-35, -24, 35, 24).intersects(target.body))
                ctx.applyEffect({InteractionEffect::Damage, target.id, 17, 25, 0., {}, false, "hell fang"});
        }};
}
}
