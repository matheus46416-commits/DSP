#pragma once
#include "ImmediateInteraction.h"

namespace dsp {
inline ImmediateInteraction endermanInteraction(InteractionManager &manager) {
    return {"Enderman", 5500,
        [](const InteractionContext &, const InteractionDemon &d) { return !d.body.isEmpty(); },
        [&manager](const InteractionContext &c, const InteractionDemon &d) {
            const InteractionDemon *passenger = nullptr;
            int nearest = 76;
            for (const auto &candidate : c.demons) {
                const int distance = (candidate.body.center() - d.body.center()).manhattanLength();
                if (candidate.available && !candidate.dragging && !candidate.body.isEmpty() &&
                    candidate.id != d.id && distance < nearest) {
                    passenger = &candidate;
                    nearest = distance;
                }
            }
            const QRect group = passenger ? d.body.united(passenger->body) : d.body;
            const auto area = std::find_if(c.workAreas.begin(), c.workAreas.end(),
                                           [&](const auto &r) { return r.contains(d.body.center()); });
            if (area == c.workAreas.end() || area->width() < group.width() ||
                area->height() < group.height())
                return;
            const QPoint destination(c.randomInclusive(area->left(), area->right() - group.width() + 1),
                                     c.randomInclusive(area->top(), area->bottom() - group.height() + 1));
            const QPoint offset = destination - group.topLeft();
            c.applyEffect({InteractionEffect::Teleport, d.id, 0, 0, 0, offset});
            if (passenger) {
                constexpr double carrySeconds = .8;
                c.applyEffect({InteractionEffect::Carried, passenger->id, 0, 0,
                               carrySeconds, {}, false, "enderman:" + d.id});
            }
            for (const QPoint center : {d.body.center(), d.body.center() + offset}) {
                for (int i = 0; i < 8; ++i)
                    manager.spawnOriginal({InteractionParticle::Kind::Spark, center,
                                   QPointF(c.randomInclusive(-65, 65), c.randomInclusive(-65, 65)),
                                   .6, 0xffa94cfa});
            }
        }};
}
}
