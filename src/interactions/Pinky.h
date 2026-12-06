#pragma once
#include "ImmediateInteraction.h"

namespace dsp {
inline ImmediateInteraction pinkyInteraction(InteractionManager &manager) {
    return {"Pinky", 7500, interactionTrigger::all({
        interactionTrigger::cursorSpeed(800), interactionTrigger::cursorNear(130)}),
        [&manager](const InteractionContext &ctx, const InteractionDemon &actor) {
            const int signedDistance = ctx.cursor.x() - actor.body.center().x();
            const int delta = std::clamp(signedDistance, -150, 150);
            const QRect path = actor.body.united(actor.body.translated(delta, 0));
            for (const auto &target : ctx.demons)
                if (target.available && !target.dragging && target.id != actor.id &&
                    path.intersects(target.body))
                    ctx.applyEffect({InteractionEffect::Teleport, target.id, 0, 0, 0,
                                     QPoint(delta < 0 ? -55 : 55, 0)});
            ctx.applyEffect({InteractionEffect::Teleport, actor.id, 0, 0, 0, QPoint(delta, 0)});
            manager.spawn({InteractionParticle::Kind::Smoke, actor.body.center(), {}, .35, 0xffb1abb7});
        }};
}
}
