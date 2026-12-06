#pragma once
#include "interactions/Frost.h"

namespace dsp {
inline ImmediateInteraction frostInteractionLegacy(InteractionManager &manager, QString species,
                                            double seconds, unsigned color) {
    return {std::move(species), 8500, interactionTrigger::any({
        interactionTrigger::cursorNear(32), interactionTrigger::nearby(60)}),
        [&manager, seconds, color](const InteractionContext &ctx, const InteractionDemon &actor) {
            const InteractionDemon *closest = nullptr;
            int distance = 100;
            for (const auto &target : ctx.demons) {
                if (!target.available || target.id == actor.id || target.dragging)
                    continue;
                const int gap = (target.body.center() - actor.body.center()).manhattanLength();
                if (gap < distance) {
                    closest = &target;
                    distance = gap;
                }
            }
            if (closest)
                ctx.applyEffect({InteractionEffect::Freeze, closest->id, 0, 0, seconds});
            const QPoint center = closest ? closest->body.center() : ctx.cursor;
            InteractionParticle ice{InteractionParticle::Kind::Ice, center, {}, 1., color, 120};
            ice.sprite = {"ice",0,8,1};
            manager.spawn(ice);
            for (int i = 0, n = qRound(12*ctx.intensity); i < n; ++i) {
                InteractionParticle snow{InteractionParticle::Kind::Snow,
                    actor.body.center()+QPoint(ctx.randomInclusive(-45,45),-45), QPointF(0,40), 1.1};
                snow.sprite = {"snowflake",ctx.randomInclusive(0,7),1,2};
                snow.sprite.tint = color;
                manager.spawn(snow);
            }
        }};
}
}
