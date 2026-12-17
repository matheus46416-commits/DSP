#pragma once
#include "Motion.h"
namespace dsp {
inline MotionInteraction metaKnightInteraction(InteractionManager &manager) {
    return {"MetaKnight", 8000, .7, interactionTrigger::cursorNear(100), nearestDemon(140),
        [&manager](const auto &ctx, const auto &actor, const auto &target, double before, double now) {
            if (before == 0.)
                for (int i = -4; i <= 4; ++i)
                    manager.spawn({InteractionParticle::Kind::Aura, actor.body.center(),
                                   QPointF(i * 22, -28), .38, 0xff7256b5});
            if (now < .46)
                moveTowards(ctx, actor, target.body.center(), (now - before) * 280.);
            else if (before < .46 && actor.body.adjusted(-28, -28, 28, 28).intersects(target.body))
                ctx.applyEffect({InteractionEffect::Damage, target.id, 20, 29, 0., {}, false, "tempest"});
        }};
}
}
