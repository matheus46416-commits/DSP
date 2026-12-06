#pragma once
#include "Motion.h"
namespace dsp {
inline MotionInteraction knucklesInteraction(InteractionManager &manager) {
    return {"Knuckles", 11500, 1.15, interactionTrigger::nearby(120), nearestDemon(185),
        [&manager](const auto &ctx, const auto &actor, const auto &target, double before, double now) {
            if (now < .8) {
                moveTowards(ctx, actor, target.body.center() + QPoint(0, 55), (now - before) * 210.);
                if (int(now * 11) != int(before * 11))
                    manager.spawn({InteractionParticle::Kind::Fragment, actor.body.center(),
                                   QPointF(0, -50), .45, 0xffaf7856});
            } else if (before < .8) {
                ctx.applyEffect({InteractionEffect::Teleport, target.id, 0, 0, 0., QPoint(0, -75)});
                manager.spawn({InteractionParticle::Kind::Shockwave, target.body.center(), {}, .5, 0xfffe9460});
            }
        }};
}
}
