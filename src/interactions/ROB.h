#pragma once
#include "Motion.h"
namespace dsp {
inline MotionInteraction robInteraction(InteractionManager &manager) {
    return {"ROB", 12000, 1.8, interactionTrigger::cursorNear(80),
        [](const auto &, const auto &actor) { return &actor; },
        [&manager](const auto &ctx, const auto &actor, const auto &, double before, double now) {
            const int step = std::min(3, int(now * 2.5));
            if (step == int(before * 2.5))
                return;
            const auto center = actor.body.bottomLeft();
            const bool team = std::any_of(ctx.demons.begin(), ctx.demons.end(), [&](const auto &d) {
                return d.available && d.id != actor.id && (d.species == "ROB" || d.species == "MegaMan") &&
                       (d.body.center() - actor.body.center()).manhattanLength() < 130;
            });
            for (int column = 0; column < (team ? 2 : 1); ++column)
                manager.spawn({InteractionParticle::Kind::Crate, center + QPoint(-40 - 50 * column, -step * 45),
                               {}, 2., 0xffa6b8ba});
            if (step == 3)
                manager.spawn({InteractionParticle::Kind::Spark, center + QPoint(-40, -160), {}, 1., 0xff8dff77});
        }};
}
}
