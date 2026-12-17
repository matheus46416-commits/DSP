#pragma once
#include "Motion.h"

namespace dsp {
inline MotionInteraction marioInteraction(InteractionManager &manager, QString species) {
    const bool pixel = species == "Mario8Bit";
    return {std::move(species), 9500, .95,
        interactionTrigger::any({interactionTrigger::cursorNear(48), interactionTrigger::nearby(75)}),
        [](const auto &, const auto &actor) { return &actor; },
        [&manager, pixel](const auto &ctx, const auto &actor, const auto &, double before, double now) {
            if (before == 0. && interactionTrigger::cursorNear(48)(ctx, actor)) {
                ctx.applyEffect({InteractionEffect::Grow, actor.id, 0, 0, 4.});
                manager.spawn({InteractionParticle::Kind::Bubble, actor.body.center(),
                               QPointF(0, -30), .65, pixel ? 0xffff4444u : 0xffff884du});
            }
            const auto *target = nearestDemon(105)(ctx, actor);
            if (!target || target->body.height() >= actor.body.height())
                return;
            if (now < .57)
                moveTowards(ctx, actor, target->body.center() - QPoint(0, 62), (now - before) * 180.);
            else {
                moveTowards(ctx, actor, target->body.center(), (now - before) * 220.);
                if (before < .78 && now >= .78 &&
                    actor.body.adjusted(-18, -18, 18, 18).intersects(target->body))
                    ctx.applyEffect({InteractionEffect::Damage, target->id, 12, 18, 0., {}, false, "lunge"});
            }
        }};
}
}
