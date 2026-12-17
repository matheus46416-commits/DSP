#pragma once
#include "Motion.h"
namespace dsp {
inline MotionInteraction evokerInteraction(InteractionManager &manager) {
    return {"Evoker", 10000, 2.3, interactionTrigger::cursorNear(190),
        [](const auto &, const auto &actor) { return &actor; },
        [&manager](const auto &ctx, const auto &actor, const auto &, double before, double now) {
            const auto origin = actor.body.bottomLeft();
            const int step = int(now * 10);
            if (step != int(before * 10) && step <= 10) {
                const QPoint fang(origin.x() + (ctx.cursor.x() - origin.x()) * step / 10, origin.y());
                manager.spawn({InteractionParticle::Kind::Fragment, fang, QPointF(0, -90), .3, 0xffdbd9bd});
            }
            if (int(now * 2) == int(before * 2))
                return;
            for (const auto &target : ctx.demons)
                if (target.available && target.id != actor.id &&
                    std::abs(actor.body.bottom() - target.body.bottom()) < 35 &&
                    std::abs(origin.x() - target.body.center().x()) < 240) {
                    ctx.applyEffect({InteractionEffect::Damage, target.id, 3, 5, 0., {}, false, "feral bite"});
                    manager.spawn({InteractionParticle::Kind::Spark, target.body.center(),
                                   QPointF(15, -30), .35, 0xffa6d8e7});
                }
        }};
}
}
