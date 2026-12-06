#pragma once
#include "Ghosts.h"

namespace dsp {
inline ImmediateInteraction luigiInteraction(InteractionManager &manager) {
    const auto ghostNearby = [](const InteractionContext &ctx, const InteractionDemon &actor) {
        const auto area = actor.body.adjusted(-160, -110, 160, 110);
        const InteractionDemon *closest = nullptr;
        int distance = 0;
        for (const auto &candidate : ctx.demons) {
            if (!candidate.available || candidate.dragging || !ghostSpecies(candidate.species) ||
                !area.intersects(candidate.body))
                continue;
            const int gap = (candidate.body.center() - actor.body.center()).manhattanLength();
            if (!closest || gap < distance) {
                closest = &candidate;
                distance = gap;
            }
        }
        return closest;
    };
    return {"Luigi", 7800,
        [ghostNearby](const auto &ctx, const auto &actor) {
            return ghostNearby(ctx, actor) || interactionTrigger::cursorNear(28)(ctx, actor);
        },
        [&manager, ghostNearby](const InteractionContext &ctx, const InteractionDemon &actor) {
            const QPoint anchor = actor.body.center();
            if (const auto *ghost = ghostNearby(ctx, actor)) {
                const QPoint delta = anchor - ghost->body.center();
                ctx.applyEffect({InteractionEffect::Teleport, ghost->id, 0, 0, 0, delta * .65});
                ctx.applyEffect({InteractionEffect::Stun, ghost->id, 0, 0, 1.2});
                for (int i = 0; i < 12; ++i)
                    manager.spawn({InteractionParticle::Kind::Trail,
                                   QPointF(ghost->body.center()) + QPointF(delta) * (i / 11.),
                                   QPointF(delta) * .6, .4, 0xffbbf2e8});
            } else {
                const int direction = ctx.cursor.x() <= anchor.x() ? 1 : -1;
                ctx.applyEffect({InteractionEffect::Teleport, actor.id, 0, 0, 0, QPoint(direction * 100, 0)});
                manager.spawn({InteractionParticle::Kind::Bubble, anchor, QPointF(0, -45), .6, 0xfff0f5fc});
            }
        }};
}
}
