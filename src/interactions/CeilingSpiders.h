#pragma once
#include "Motion.h"

namespace dsp {
inline MotionInteraction ceilingSpiderInteraction(InteractionManager &manager, QString species) {
    return {std::move(species), 12500, 2.8,
        [](const InteractionContext &ctx, const InteractionDemon &actor) {
            return ctx.cursor.y() > actor.body.top() &&
                   std::abs(ctx.cursor.x() - actor.body.center().x()) < 100;
        },
        [](const auto &, const auto &actor) { return &actor; },
        [&manager](const auto &ctx, const auto &actor, const auto &, double before, double now) {
            const QPoint center = actor.body.center();
            const auto work = std::find_if(ctx.workAreas.begin(), ctx.workAreas.end(),
                                           [&](const QRect &area) { return area.contains(center); });
            if (work == ctx.workAreas.end())
                return;
            const int ceiling = work->top() + actor.body.height() / 2;
            const QPoint goal = now < .85 ? QPoint(center.x(), ceiling)
                : QPoint(ctx.cursor.x(), std::max(ceiling, ctx.cursor.y() - actor.body.height() / 2));
            moveTowards(ctx, actor, goal, (now - before) * 310.);
            if (now >= .85 && int(before * 15) != int(now * 15))
                for (int i = 0; i < 24; ++i)
                    manager.spawn({InteractionParticle::Kind::Web,
                                   QPointF(center.x(), work->top() + (center.y() - work->top()) * (i / 23.)),
                                   {}, .105, 0xffdddde8});
        }};
}
}
