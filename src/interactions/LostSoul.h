#pragma once
#include "ImmediateInteraction.h"

namespace dsp {
inline ImmediateInteraction lostSoulInteraction(InteractionManager &manager) {
    return {"LostSoul", 9200, interactionTrigger::any({
        interactionTrigger::cursorNear(100), interactionTrigger::sameHeight()}),
        [&manager](const InteractionContext &ctx, const InteractionDemon &actor) {
            const QPoint origin = actor.body.center();
            QPoint destination = ctx.cursor;
            if (!interactionTrigger::cursorNear(100)(ctx, actor)) {
                int distance = 181;
                for (const auto &target : ctx.demons) {
                    const int gap = (target.body.center() - origin).manhattanLength();
                    if (target.available && target.id != actor.id && gap < distance &&
                        target.body.top() <= actor.body.bottom() && target.body.bottom() >= actor.body.top()) {
                        destination = target.body.center();
                        distance = gap;
                    }
                }
                if (distance == 181)
                    return;
            }
            const QPoint travel = destination - origin;
            const auto steps = std::max(1, travel.manhattanLength() / 6);
            QString hit;
            for (int i = 1; i <= steps && hit.isEmpty(); ++i) {
                const QPoint position = origin + travel * (double(i) / steps);
                const QRect body = actor.body.translated(position - origin);
                for (const auto &target : ctx.demons)
                    if (target.available && target.id != actor.id && body.intersects(target.body)) {
                        hit = target.id;
                        destination = position;
                        break;
                    }
            }
            if (!hit.isEmpty())
                ctx.applyEffect({InteractionEffect::Damage, hit, 18, 24, 0., {}, false, "hell burner"});
            ctx.applyEffect({InteractionEffect::Teleport, actor.id, 0, 0, 0, destination - origin});
            for (int i = 1; i <= 9; ++i)
                manager.spawn({InteractionParticle::Kind::Flame,
                               QPointF(origin) + QPointF(destination - origin) * (i / 9.),
                               QPointF(0, -25), .45, 0xffff7d48});
        }};
}
}
