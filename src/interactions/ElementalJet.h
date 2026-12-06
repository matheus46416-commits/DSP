#pragma once
#include "ImmediateInteraction.h"
#include <cmath>

namespace dsp {
inline ImmediateInteraction elementalJet(InteractionManager &manager, QString species,
                                           InteractionProjectile::Element element) {
    const bool fire = element == InteractionProjectile::Element::Fire;
    return {std::move(species), 7500, interactionTrigger::cursorNear(70),
        [&manager, element, fire](const InteractionContext &ctx, const InteractionDemon &actor) {
            const InteractionDemon *target = nullptr;
            int best = 301;
            for (const auto &other : ctx.demons) {
                if (!other.available || other.id == actor.id || other.body.isEmpty())
                    continue;
                const int distance = (other.body.center() - actor.body.center()).manhattanLength();
                if (distance < best) {
                    best = distance;
                    target = &other;
                }
            }
            if (!target)
                return;
            const QPointF direction = target->body.center() - actor.body.center();
            const double length = std::hypot(direction.x(), direction.y());
            if (length < 1.)
                return;
            manager.launch({actor.id, target->id, actor.body.center(), direction * (230. / length),
                            2., fire ? 28 : 21, 0, fire ? 0xffff8840u : 0xff54d7ffu, false, element});
        }};
}
}
