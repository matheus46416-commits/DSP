#pragma once
#include "Motion.h"
#include <cmath>
namespace dsp {
inline MotionInteraction donkeyKongInteraction(InteractionManager &manager) {
    return {"DonkeyKong", 11000, 1., interactionTrigger::nearby(150), nearestDemon(250, true),
        [&manager](const auto &, const auto &actor, const auto &target, double before, double now) {
            if (now < .7 && int(now * 9) != int(before * 9))
                manager.spawn({InteractionParticle::Kind::Shockwave, actor.body.center(), {}, .26, 0xffeeaa73});
            if (before >= .7 || now < .7)
                return;
            const QPointF origin(actor.body.center().x(), target.body.bottom() - 5);
            const QPointF delta = QPointF(target.body.center().x(), origin.y()) - origin;
            const double distance = std::max(1., std::abs(delta.x()));
            manager.launch({actor.id, target.id, origin, delta * (220. / distance),
                            3., 26, 0, 0xffbf7438});
        }};
}
}
