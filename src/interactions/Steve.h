#pragma once
#include "Motion.h"

namespace dsp {
inline MotionInteraction steveInteraction(InteractionManager &manager) {
    return {"Steve", 12000, 2.6,
        interactionTrigger::all({interactionTrigger::cursorNear(95), interactionTrigger::cursorIdle(1.4)}),
        [](const auto &, const auto &actor) { return &actor; },
        [&manager](const auto &ctx, const auto &actor, const auto &, double before, double now) {
            const QPoint anchor = ctx.cursor;
            if (now < 1.15 && int(now * 12) != int(before * 12))
                manager.spawn({InteractionParticle::Kind::Fragment, anchor,
                               QPointF(ctx.randomInclusive(-55, 55), -48), .45, 0xffc2a488});
            if (before >= 1.15 || now < 1.15)
                return;
            const bool wall = nearestDemon(135)(ctx, actor) != nullptr;
            for (int row = 0; row < (wall ? 2 : 1); ++row)
                for (int col = -1; col <= 1; ++col)
                    manager.spawn({InteractionParticle::Kind::Crate, anchor + QPoint(col * 50, -row * 48),
                                   {}, 2., (row + col) % 2 ? 0xff77905cU : 0xff896949U});
        }};
}
}
