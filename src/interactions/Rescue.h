#pragma once
#include "Motion.h"

namespace dsp {
inline MotionInteraction rescueInteraction(InteractionManager &manager) {
    const auto findZelda = [](const InteractionContext &ctx, const InteractionDemon &actor)
        -> const InteractionDemon * {
        for (const auto &event : ctx.events) {
            if (event.type != InteractionEventType::Capture)
                continue;
            const auto *zelda = ctx.find(event.target);
            if (zelda && zelda->available && !zelda->dragging && zelda->species == "Zelda" &&
                (zelda->body.center() - actor.body.center()).manhattanLength() <= 320)
                return zelda;
        }
        return nullptr;
    };
    MotionInteraction rule{"Mario", 7500, 1.7,
        [](const InteractionContext &ctx, const InteractionDemon &) {
            return std::any_of(ctx.events.begin(), ctx.events.end(), [](const auto &event) {
                return event.type == InteractionEventType::Capture;
            });
        }, findZelda,
        [&manager](const auto &ctx, const auto &actor, const auto &zelda, double before, double now) {
            const auto delta = zelda.body.center() - actor.body.center();
            if (delta.manhattanLength() > 45) {
                moveTowards(ctx, actor, zelda.body.center(), (now - before) * 250.);
                return;
            }
            if (now < .45)
                return;
            manager.publish({InteractionEventType::Rescue, actor.id, zelda.id});
            moveTowards(ctx, zelda, actor.body.center() + QPoint(-35, -10), (now - before) * 195.);
            if (int(now * 8) != int(before * 8))
                manager.spawn({InteractionParticle::Kind::Spark, zelda.body.center(), QPointF(0, -25),
                               .25, 0xffffe88a});
        }};
    rule.id = "Mario.Rescue";
    rule.priority = 60;
    return rule;
}
}
