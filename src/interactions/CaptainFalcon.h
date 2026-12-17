#pragma once
#include "Motion.h"
namespace dsp {
inline MotionInteraction captainFalconInteraction(InteractionManager &manager) {
    return {"CaptainFalcon", 13000, .95, interactionTrigger::nearby(150), nearestDemon(185, true),
        [&manager](const auto &ctx, const auto &actor, const auto &target, double before, double now) {
            if (now < .62)
                moveTowards(ctx, actor, target.body.center(), (now - before) * 145.);
            if (before >= .62 || now < .62)
                return;
            const int side = target.body.center().x() < actor.body.center().x() ? -1 : 1;
            ctx.applyEffect({InteractionEffect::Damage, target.id, 60, 80, 0., {}, false, "spiral viper"});
            ctx.applyEffect({InteractionEffect::Teleport, target.id, 0, 0, 0., QPoint(side * 95, -35)});
            for (int i = 0; i < 12; ++i)
                manager.spawn({InteractionParticle::Kind::Flame, target.body.center(),
                               QPointF(side * (30 + i * 6), (i - 6) * 8), .4, 0xffff7539});
        }};
}
}
