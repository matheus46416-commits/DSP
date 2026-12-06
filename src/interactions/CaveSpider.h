#pragma once
#include "ImmediateInteraction.h"

namespace dsp {
inline ImmediateInteraction caveSpiderInteraction(InteractionManager &manager) {
    return {"CaveSpider", 8000, interactionTrigger::nearby(100),
        [&manager](const InteractionContext &ctx, const InteractionDemon &actor) {
            const InteractionDemon *closest = nullptr;
            int distance = 101;
            for (const auto &target : ctx.demons) {
                const int current = (actor.body.center() - target.body.center()).manhattanLength();
                if (target.available && target.id != actor.id && current < distance) {
                    closest = &target;
                    distance = current;
                }
            }
            if (!closest)
                return;
            ctx.applyEffect({InteractionEffect::Stun, closest->id, 0, 0, 2.4});
            const QPointF origin = actor.body.center();
            const QPointF delta = closest->body.center() - actor.body.center();
            for (int i = 0; i < 12; ++i)
                manager.spawn({InteractionParticle::Kind::Web, origin + delta * (i / 11.), {}, .45, 0xfff0f0f0});
        }};
}
}
