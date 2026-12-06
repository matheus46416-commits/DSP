#pragma once
#include "Motion.h"
#include <cmath>

namespace dsp {
inline MotionInteraction cacodemonInteraction(InteractionManager &manager) {
    constexpr double launchTime = .80;
    return {"Cacodemon", 9800, 1.3, [](const auto &, const auto &actor) { return !actor.body.isEmpty(); },
        [](const auto &, const auto &actor) { return &actor; },
        [&manager, fired = false](const auto &ctx, const auto &actor, const auto &, double before, double now) mutable {
            if (before == 0.) {
                fired = false;
                ctx.applyEffect({InteractionEffect::PlayAttack,actor.id});
                return;
            }
            if (fired || now < launchTime || !actor.mouth)
                return;
            const int side = actor.facesRight ? 1 : -1;
            const QPoint origin = *actor.mouth;
            fired = true;
            const QPointF velocity(side * 290., 0.);
            InteractionProjectile shot{actor.id,{},origin,velocity,1.6,30,0,0xff72c9ff};
            shot.hitAlongPath = true;
            for (const auto &monitor : ctx.monitors) {
                if (monitor.contains(origin)) {
                    const int edge = side > 0 ? monitor.right() : monitor.left();
                    shot.remaining = (std::abs(edge - origin.x()) + 1) / std::abs(velocity.x());
                    break;
                }
            }
            shot.sprite = {"caco-fireball", 0, 2, 2, 10.};
            shot.sprite.loop = true;
            shot.sprite.fade = false;
            shot.showAtOrigin = true;
            manager.launch(shot);
        }};
}
}
