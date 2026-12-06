#pragma once
#include "Motion.h"
#include <QSet>

namespace dsp {
inline MotionInteraction masterHandInteraction(InteractionManager &manager) {
    constexpr double releaseTime = 2.65;
    return {"MasterHand", 45000, 3.6, interactionTrigger::count(2),
        [&manager](const auto &ctx, const auto &actor) -> const InteractionDemon * {
            const InteractionDemon *selected = nullptr;
            int seen = 0;
            for (const auto &target : ctx.demons)
                if (target.id != actor.id && target.available && !target.dragging &&
                    !manager.isActive(target.id) && ctx.randomInclusive(1,++seen) == 1)
                    selected = &target;
            return selected;
        },
        [&manager, origins = QMap<QString,QPoint>(), grips = QSet<QString>()](const auto &ctx, const auto &actor, const auto &target,
                                                    double before, double now) mutable {
            if (before == 0.) {
                grips.remove(actor.id);
                origins.insert(actor.id, actor.body.center());
                for (auto it = origins.begin(); it != origins.end();)
                    if (!ctx.find(it.key())) it = origins.erase(it); else ++it;
            }
            const double dt = now - before;
            const QPoint above = target.body.center() - QPoint(0,24);
            if (!grips.contains(actor.id) && now < releaseTime) {
                if ((actor.body.center() - above).manhattanLength() > 6) {
                    moveTowards(ctx, actor, above, dt*620.);
                    return;
                }
                grips.insert(actor.id);
                InteractionParticle impact{InteractionParticle::Kind::Spark, target.body.center(),{},.4};
                impact.sprite = {"flash",0,1,2};
                manager.spawn(impact);
            }
            if (grips.contains(actor.id) && now < releaseTime) {
                ctx.applyEffect({InteractionEffect::Carried,target.id,0,0,.12,{},false,actor.id});
                moveTowards(ctx,target,actor.body.center()+QPoint(0,24),dt*650.);
                for (const auto &area : ctx.workAreas)
                    if (area.contains(actor.body.center())) {
                        moveTowards(ctx,actor,area.topRight()-QPoint(70,70),dt*330.);
                        break;
                    }
            } else {
                ctx.applyEffect({InteractionEffect::Carried,target.id});
                moveTowards(ctx,actor,origins.value(actor.id),dt*620.);
            }
        }, {}, 0., true};
}
}
