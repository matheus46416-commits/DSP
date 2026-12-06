#pragma once
#include "Motion.h"

namespace dsp {
inline MotionInteraction pigmanPursuit(InteractionManager &manager) {
    MotionInteraction rule{"ZombiePigman", 10000, 4.,
        [](const auto &ctx, const auto &) {
            return std::any_of(ctx.events.begin(), ctx.events.end(), [&](const auto &event) {
                const auto *target = ctx.find(event.target);
                return (event.type == InteractionEventType::Click || event.type == InteractionEventType::Damage) &&
                       target && target->species == "ZombiePigman";
            });
        },
        [](const auto &, const auto &actor) { return &actor; },
        [&manager](const auto &ctx, const auto &actor, const auto &, double before, double now) {
            moveTowards(ctx, actor, QPoint(ctx.cursor.x(), actor.body.center().y()), (now - before) * 210.);
            if (int(now * 5) != int(before * 5))
                manager.spawn({InteractionParticle::Kind::Alert, actor.body.center() - QPoint(0, 28),
                               {}, .22, 0xffff7d38});
        }};
    rule.id += ".Pursuit";
    rule.maxConcurrent = 32;
    rule.priority = 70;
    return rule;
}
}
