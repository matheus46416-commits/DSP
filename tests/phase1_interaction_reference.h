#pragma once
// Frozen phase-1 implementations for differential regression tests.
#include "interactions/AngelChoir.h"
#include "interactions/Ofanim.h"
#include "interactions/Ghosts.h"
#include "interactions/Snowman.h"
namespace dsp {
inline ImmediateInteraction angelChoirLegacy(InteractionManager &manager, QString species, unsigned color) {
    return {std::move(species), 8500,
        [](const InteractionContext &ctx, const InteractionDemon &actor) {
            const QRect area = actor.body.adjusted(-200, -140, 200, 140);
            return std::count_if(ctx.demons.begin(), ctx.demons.end(), [&](const auto &d) {
                return d.available && choirMember(d.species) && area.intersects(d.body);
            }) >= 3;
        },
        [&manager, color](const InteractionContext &ctx, const InteractionDemon &actor) {
            const QRect area = actor.body.adjusted(-145, -110, 145, 110);
            for (const auto &target : ctx.demons)
                if (target.available && area.intersects(target.body))
                    ctx.applyEffect({InteractionEffect::Defense, target.id, 0, 0, 4.});
            const QPoint center = actor.body.center();
            for (int i = 0; i < 12; ++i)
                manager.spawn({InteractionParticle::Kind::Aura, center,
                               QPointF(ctx.randomInclusive(-60, 60), ctx.randomInclusive(-75, -20)),
                               .7, color});
        }};
}

inline ImmediateInteraction ofanimInteractionLegacy(InteractionManager &manager) {
    ImmediateInteraction rule{"Ofanim", 10500, interactionTrigger::nearby(14),
        [&manager](const InteractionContext &ctx, const InteractionDemon &actor) {
            for (const auto &target : ctx.demons) {
                if (!target.available || target.dragging || target.id == actor.id ||
                    !actor.body.adjusted(-14, -14, 14, 14).intersects(target.body))
                    continue;
                const int side = target.body.center().x() < actor.body.center().x() ? -1 : 1;
                ctx.applyEffect({InteractionEffect::Teleport, target.id, 0, 0, 0, QPoint(75 * side, -18)});
            }
            const QPoint center = actor.body.center();
            for (int i = 0; i < 16; ++i)
                manager.spawn({InteractionParticle::Kind::Flame, center,
                               QPointF(ctx.randomInclusive(-80, 80), ctx.randomInclusive(-80, 80)),
                               .55, 0xffffa239});
        }};
    rule.priority = 5;
    rule.id = "Ofanim.Push";
    return rule;
}

inline ImmediateInteraction ghostInteractionLegacy(InteractionManager &manager, QString species,
                                            unsigned color) {
    return {std::move(species), 11000, interactionTrigger::cursorNear(42),
        [&manager, color](const InteractionContext &ctx, const InteractionDemon &actor) {
            const QPointF origin = actor.body.center();
            const QPointF direction = ctx.cursor - actor.body.center();
            for (int i = 0; i < 9; ++i)
                manager.spawn({InteractionParticle::Kind::Smoke, origin + direction * (i / 8.),
                               QPointF((i % 2 ? 1 : -1) * 21, -20), .7, color});
        }};
}

inline ImmediateInteraction snowmanInteractionLegacy(InteractionManager &manager) {
    return {"Snowman", 12000,
        interactionTrigger::all({interactionTrigger::cursorNear(95), interactionTrigger::cursorIdle(2.)}),
        [&manager](const InteractionContext &ctx, const InteractionDemon &actor) {
            const auto area = std::find_if(ctx.workAreas.begin(), ctx.workAreas.end(),
                [&](const QRect &bounds) { return bounds.contains(actor.body.center()); });
            if (area == ctx.workAreas.end() || area->height() < 70)
                return;
            for (int i = 0; i < 36; ++i) {
                const QPointF start(ctx.randomInclusive(area->left(), area->right()),
                                    ctx.randomInclusive(area->bottom() - 65, area->bottom() - 30));
                manager.spawn({InteractionParticle::Kind::Snow, start,
                               QPointF(0., ctx.randomInclusive(10, 20)), 1.4, 0xffecf9ff});
            }
        }};
}

}
