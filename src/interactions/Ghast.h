#pragma once
#include "Motion.h"

namespace dsp {
inline MotionInteraction ghastInteraction(InteractionManager &manager) {
    constexpr double shotTime = .18;
    return {"Ghast", 10500, .55,
        [](const auto &, const auto &) { return true; },
        [](const auto &, const auto &actor) { return &actor; },
        [&manager](const auto &ctx, const auto &actor, const auto &, double before, double now) {
            if (before >= shotTime || now < shotTime)
                return;
            const int direction = actor.facesRight ? 1 : -1;
            if (!actor.mouth)
                return;
            const QPoint origin = *actor.mouth;
            if (ctx.applyEffect)
                ctx.applyEffect({InteractionEffect::PlayAttack, actor.id, 0, 0, 0., {}, false, "ghast-mouth"});
            constexpr double gravity = 350.;
            InteractionProjectile shot{actor.id, {}, origin, QPointF(direction * 280., -55.),
                                        1.5, 38, 0, 0xffff792b,
                                        false, InteractionProjectile::Element::Fire, true};
            shot.gravity = gravity;
            shot.sprite = {"fireball",0,1,2};
            shot.sprite.angle = 340.;
            shot.showAtOrigin = true;
            manager.launch(shot);
        }};
}
}
