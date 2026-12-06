#pragma once

#include "Motion.h"

namespace dsp {
inline const InteractionDemon *selectThorTarget(const InteractionContext &ctx,
                                                const InteractionDemon &actor) {
    for (const auto &target : ctx.demons) {
        if (target.species != "Creeper" || !target.available || target.charged ||
            target.dragging || target.body.isEmpty())
            continue;
        for (const QRect &screen : ctx.monitors) {
            if (screen.contains(actor.body.center()) && screen.contains(target.body.center()))
                return &target;
        }
    }
    return nullptr;
}

inline MotionInteraction thorInteraction(InteractionManager &manager) {
    return {"Thor", 1400, 1.1,
        [](const InteractionContext &, const InteractionDemon &) { return true; },
        &selectThorTarget,
        [&manager](const InteractionContext &ctx, const InteractionDemon &actor,
                   const InteractionDemon &target, double before, double now) {
            if (before == 0.)
                ctx.applyEffect({InteractionEffect::PlayAttack, actor.id});
            if (before >= .55 || now < .55 || target.charged)
                return;
            const QPoint center = target.body.center();
            for (const auto &screen : ctx.monitors)
                if (screen.contains(center)) {
                    manager.spawn({InteractionParticle::Kind::Lightning, center, {}, .64,
                                   0xffffffff, center.y() - screen.top()});
                    break;
                }
            ctx.applyEffect({InteractionEffect::Lightning, target.id});
        }};
}
}
