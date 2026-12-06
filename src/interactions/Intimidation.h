#pragma once
#include "Motion.h"

namespace dsp {
inline const QStringList intimidatingSpecies{"Cyberdemon", "SpiderMastermind", "BaronOfHell"};
inline MotionInteraction intimidate(InteractionManager &manager, const QString &species) {
    return {species, 500, 2.5,
        interactionTrigger::nearby(600),
        [](const auto &, const auto &actor) { return &actor; },
        [&manager](const auto &ctx, const auto &actor, const auto &, double before, double now) {
            const int radius = std::max(160, qRound(actor.body.height()*1.5));
            for (const auto &target : ctx.demons) {
                const QPoint d = target.body.center() - actor.body.center();
                if (!target.available || target.dragging || target.id == actor.id ||
                    intimidatingSpecies.contains(target.species) || target.body.height() > actor.body.height()*.6 ||
                    QPoint::dotProduct(d,d) > radius*radius)
                    continue;
                ctx.applyEffect({InteractionEffect::Slow,target.id,0,0,.3});
                if (int(before*12) != int(now*12)) {
                    InteractionParticle sweat{InteractionParticle::Kind::Spark,
                        QPointF(target.body.right()+14,target.body.top()+3*std::sin(now*2.5)),{},.095};
                    sweat.sprite = {"sweat",0,1,target.body.height()>70?2:1};
                    sweat.sprite.fade = false;
                    manager.spawn(sweat);
                }
            }
        }};
}
}
