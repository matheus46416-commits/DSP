#pragma once
#include "Motion.h"
#include <cmath>
namespace dsp {
inline MotionInteraction samusInteraction(InteractionManager &manager) {
    return {"Samus", 9500, 1.6, interactionTrigger::cursorNear(100), nearestDemon(270),
        [&manager](const auto &ctx, const auto &actor, const auto &target, double before, double now) {
            const auto origin = actor.body.center();
            const bool charge = ctx.cursorIdle > 1.;
            if (now < 1.05) {
                if (!charge)
                    moveTowards(ctx, actor, QPoint(target.body.center().x(), origin.y()), (now - before) * 210.);
                if (int(now * 10) != int(before * 10))
                    manager.spawn({InteractionParticle::Kind::Aura, origin, {}, .16, charge ? 0xff73dcffu : 0xffff9850u});
                return;
            }
            if (before >= 1.05)
                return;
            const QPointF delta = target.body.center() - origin;
            const double length = std::max(1., std::hypot(delta.x(), delta.y()));
            manager.launch({actor.id, target.id, origin, delta * ((charge ? 420. : 160.) / length),
                            2., charge ? 36 : 23, charge ? 0 : 45, charge ? 0xff73dcffu : 0xffff9850u});
        }};
}
}
