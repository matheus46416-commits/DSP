#pragma once
#include "Motion.h"
namespace dsp {
inline MotionInteraction hangedManInteraction(InteractionManager &manager) {
    return {"HangedMan", 13500, 1.4, interactionTrigger::cursorIdle(3.),
        [](const auto &, const auto &actor) { return &actor; },
        [&manager](const auto &, const auto &actor, const auto &, double before, double now) {
            if (int(before * 11) != int(now * 11)) {
                const QPointF origin = actor.body.center() - QPoint(0, actor.body.height() / 2);
                for (int y = 0; y < 7; ++y)
                    manager.spawn({InteractionParticle::Kind::Web, origin - QPointF(0, y * 5), {}, .14, 0xffb7a58f});
            }
        }};
}
}
