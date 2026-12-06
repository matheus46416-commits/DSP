#pragma once
#include "Motion.h"
namespace dsp {
inline MotionInteraction swordMirror(InteractionManager &manager, QString species) {
    const QString partner = species == "Marth" ? "Lucina" : "Marth";
    return {std::move(species), 10000, 1.5, interactionTrigger::nearby(130, partner),
        [partner](const auto &ctx, const auto &actor) -> const InteractionDemon * {
            for (const auto &d : ctx.demons)
                if (d.available && !d.dragging && d.species == partner &&
                    (d.body.center() - actor.body.center()).manhattanLength() < 170)
                    return &d;
            return nullptr;
        },
        [&manager](const auto &, const auto &actor, const auto &target, double before, double now) {
            if (int(now * 12) == int(before * 12))
                return;
            const int sweep = qRound((now < .75 ? now : 1.5 - now) * 70);
            manager.spawn({InteractionParticle::Kind::Ray, actor.body.center() + QPoint(sweep, -20),
                           QPointF(28, 0), .18, 0xffa7d8ff});
            manager.spawn({InteractionParticle::Kind::Ray, target.body.center() - QPoint(sweep, 20),
                           QPointF(-28, 0), .18, 0xffebaeff});
        }};
}
}
