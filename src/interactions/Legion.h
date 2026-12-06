#pragma once
#include "Motion.h"
#include <cmath>

namespace dsp {
inline MotionInteraction legionInteraction(InteractionManager &manager) {
    return {"Legion", 10000, 2.1, interactionTrigger::cursorNear(55),
        [](const auto &, const auto &actor) { return &actor; },
        [&manager](const auto &, const auto &actor, const auto &, double before, double now) {
            if (int(before * 12) == int(now * 12))
                return;
            const double spread = 70. * std::sin(now / 2.1 * 3.141592653589793);
            for (int i = 0; i < 6; ++i) {
                const double angle = i * 1.047197551196598;
                manager.spawn({InteractionParticle::Kind::Aura,
                               QPointF(actor.body.center()) + QPointF(std::cos(angle), std::sin(angle)) * spread,
                               {}, .12, 0xffb184be});
            }
        }};
}
}
