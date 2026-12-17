#pragma once
#include "Motion.h"
namespace dsp {
inline MotionInteraction judgeInteraction(InteractionManager &manager) {
    return {"MrGameAndWatch", 10000, .55, interactionTrigger::nearby(65), nearestDemon(105),
        [&manager](const auto &ctx, const auto &, const auto &target, double before, double now) {
            if (before >= .35 || now < .35)
                return;
            const int roll = ctx.randomInclusive(1, 9);
            if (roll <= 2)
                ctx.applyEffect({InteractionEffect::Heal, target.id, 8, 12});
            else if (roll <= 4)
                ctx.applyEffect({InteractionEffect::Freeze, target.id, 0, 0, 1.5});
            else
                ctx.applyEffect({InteractionEffect::Damage, target.id, roll * 4, roll * 4, 0., {}, false, "hades blast"});
            manager.spawn({InteractionParticle::Kind::Alert, target.body.center() - QPoint(0, 20),
                           QPointF(0, -24), .5, 0xfff4eee9});
        }};
}
}
