#pragma once
#include "Motion.h"
#include <cmath>
namespace dsp {
inline MotionInteraction linkWeapons(InteractionManager &manager, QString species, int variant) {
    return {std::move(species), 9000, .85, interactionTrigger::cursorNear(95), nearestDemon(220),
        [&manager, variant](const auto &, const auto &actor, const auto &target, double before, double now) {
            const auto origin = actor.body.center();
            if (before == 0.)
                for (int i = 0; i < 8; ++i)
                    manager.spawn({InteractionParticle::Kind::Fragment, origin + QPoint(i * 4, 18),
                                   QPointF((i - 4) * 14, -45), .4, variant == 1 ? 0xffa56c4d : 0xff82c566});
            if (before >= .45 || now < .45)
                return;
            const QPointF delta = target.body.center() - origin;
            const double length = std::max(1., std::hypot(delta.x(), delta.y()));
            manager.launch({actor.id, target.id, origin, delta * ((variant == 1 ? 190. : 320.) / length),
                            2., 18, variant == 1 ? 36 : 0, variant == 2 ? 0xfff1c341u : 0xff83b9e1u});
        }};
}
}
