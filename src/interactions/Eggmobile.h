#pragma once
#include "Motion.h"
namespace dsp {
inline MotionInteraction eggmobileInteraction(InteractionManager &manager) {
    return {"Eggmobile", 13000, 3., interactionTrigger::cursorNear(180),
        [](const auto &, const auto &actor) { return &actor; },
        [&manager](const auto &ctx, const auto &actor, const auto &, double before, double now) {
            const QPoint center = actor.body.center();
            const auto work = std::find_if(ctx.workAreas.begin(), ctx.workAreas.end(),
                [&](const QRect &area) { return area.contains(center); });
            if (work == ctx.workAreas.end())
                return;
            moveTowards(ctx, actor, QPoint(std::clamp(ctx.cursor.x(), work->left(), work->right()),
                                          work->top() + actor.body.height() / 2), (now - before) * 220.);
            if (int(now) != int(before))
                manager.spawn({InteractionParticle::Kind::Crate, center + QPoint(0, 22),
                               QPointF(0, 145), .85, 0xff8799a3});
        }};
}
}
