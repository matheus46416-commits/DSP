#pragma once
#include "Motion.h"
#include <cmath>
namespace dsp {
inline MotionInteraction enderDragonInteraction(InteractionManager &manager) {
    return {"EnderDragon", 14500, 3., interactionTrigger::count(3), nearestDemon(380),
        [&manager](const auto &ctx, const auto &actor, const auto &target, double before, double now) {
            const QPoint center = target.body.center();
            const double angle = now * 2.09439510239;
            const QPoint orbit = center + QPoint(qRound(165 * std::cos(angle)), qRound(90 * std::sin(angle)) - 90);
            moveTowards(ctx, actor, orbit, (now - before) * 250.);
            if (int(now * 2) == int(before * 2))
                return;
            const QRect cloud(center - QPoint(90, 42), QSize(181, 85));
            for (const auto &victim : ctx.demons)
                if (victim.available && victim.id != actor.id && cloud.intersects(victim.body))
                    ctx.applyEffect({InteractionEffect::Damage, victim.id, 4, 7, 0., {}, true, "hellfire"});
            for (int i = 0; i < 12; ++i)
                manager.spawn({InteractionParticle::Kind::Smoke, center + QPoint((i - 6) * 13, 0),
                               QPointF(0, -25), .65, 0xffaa47ba});
        }};
}
}
