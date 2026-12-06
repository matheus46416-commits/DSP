#pragma once
#include "Motion.h"
namespace dsp {
inline MotionInteraction bowserInteraction(InteractionManager &manager) {
    return {"Bowser", 10000, 3.2, interactionTrigger::nearby(180),
        [](const InteractionContext &ctx, const InteractionDemon &actor) {
            for (const auto &target : ctx.demons)
                if (target.available && !target.dragging && target.species == "Zelda" &&
                    (target.body.center() - actor.body.center()).manhattanLength() <= 240)
                    return &target;
            const auto *target = nearestDemon(230, true)(ctx, actor);
            return target && target->species != "Sheik" ? target : nullptr;
        },
        [&manager](const auto &ctx, const auto &actor, const auto &target, double before, double now) {
            const QPoint center = actor.body.center();
            const int side = target.body.center().x() < center.x() ? -1 : 1;
            if (target.species == "Zelda") {
                if (before == 0.)
                    manager.publish({InteractionEventType::Capture, actor.id, target.id});
                if (std::any_of(ctx.events.begin(), ctx.events.end(), [&](const auto &event) {
                    return event.type == InteractionEventType::Rescue && event.target == target.id;
                }))
                    return;
                moveTowards(ctx, actor, center + QPoint(-side * 95, 0), (now - before) * 115.);
                moveTowards(ctx, target, center + QPoint(side * 40, 0), (now - before) * 180.);
                return;
            }
            if (before == 0.)
                ctx.applyEffect({InteractionEffect::PlayAttack,actor.id});
            if (now <= .8 && int(now * 11) != int(before * 11)) {
                InteractionParticle flame{InteractionParticle::Kind::Flame,center+QPoint(side*30,-16),
                                          QPointF(side*310,0),.5,0xffff7439,64};
                flame.sprite = {"fire",1,6,1,13.};
                manager.spawn(flame);
            }
            if (now >= .8 && now < 2.65) {
                ctx.applyEffect({InteractionEffect::Swallowed,target.id,0,0,.12});
                moveTowards(ctx,target,center,(now-before)*450.);
            }
            if (before < 2.65 && now >= 2.65) {
                ctx.applyEffect({InteractionEffect::Swallowed,target.id});
                ctx.applyEffect({InteractionEffect::Teleport,target.id,0,0,0.,QPoint(side*210,0)});
                manager.spawn({InteractionParticle::Kind::Smoke, center+QPoint(side*210,0),{},.45,0xffbfc1d4});
            }
        }, {}, 0., true};
}
}
