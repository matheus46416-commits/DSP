#pragma once
#include "Motion.h"
namespace dsp {
inline MotionInteraction ganondorfInteraction(InteractionManager &manager) {
    return {"Ganondorf", 13500, 1.3, interactionTrigger::nearby(100), nearestDemon(155),
        [&manager](const auto &ctx, const auto &actor, const auto &, double before, double now) {
            const QPoint center = actor.body.center();
            if (now < .95 && int(now * 10) != int(before * 10))
                manager.spawn({InteractionParticle::Kind::Aura, center, QPointF(0, -36), .45, 0xff8449bf});
            if (before >= .95 || now < .95)
                return;
            for (const auto &target : ctx.demons) {
                if (!target.available || target.dragging || target.id == actor.id ||
                    (target.body.center() - center).manhattanLength() > 145)
                    continue;
                const int side = target.body.center().x() < center.x() ? -1 : 1;
                ctx.applyEffect({InteractionEffect::Teleport, target.id, 0, 0, 0., QPoint(side * 100, -10)});
            }
            manager.spawn({InteractionParticle::Kind::Shockwave, center, {}, .6, 0xffac75e0});
        }};
}
}
