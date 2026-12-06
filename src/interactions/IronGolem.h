#pragma once
#include "Intimidation.h"

namespace dsp {
inline MotionInteraction ironGolemInteraction(InteractionManager &manager) {
    const auto threat = [](const auto &ctx, const auto &ally) -> const InteractionDemon * {
        const InteractionDemon *nearest = nullptr;
        int distance = 251;
        for (const auto &d : ctx.demons) {
            const int gap = (d.body.center()-ally.body.center()).manhattanLength();
            if (d.available && d.id != ally.id && (d.doom || intimidatingSpecies.contains(d.species)) &&
                gap < distance) {
                nearest = &d;
                distance = gap;
            }
        }
        return nearest;
    };
    return {"IronGolem", 1800, 4., interactionTrigger::nearby(400),
        [threat](const auto &ctx, const auto &actor) -> const InteractionDemon * {
            const InteractionDemon *nearest = nullptr;
            int distance = 401;
            for (const auto &d : ctx.demons) {
                const int gap = (d.body.center()-actor.body.center()).manhattanLength();
                if (d.id != actor.id && d.available && d.weak && !d.dragging && gap < distance && threat(ctx,d)) {
                    nearest = &d;
                    distance = gap;
                }
            }
            return nearest;
        },
        [threat,&manager](const auto &ctx, const auto &actor, const auto &ally, double before, double now) {
            const auto *enemy = threat(ctx, ally);
            if (!enemy)
                return;
            const QPoint between = (enemy->body.center()+ally.body.center())/2;
            moveTowards(ctx,actor,between,(now-before)*260.);
            ctx.applyEffect({InteractionEffect::Defense,ally.id,0,0,.35});
            if (int(now*2)!=int(before*2)) {
                // TODO_SPRITE: clipe de guarda dedicado do Golem.
                InteractionParticle shield{InteractionParticle::Kind::Aura,ally.body.center(),{},.65,
                                           0xffffffff,std::max(45,ally.body.height()+20)};
                shield.sprite = {"barrier",0,8,1,12.};
                manager.spawn(shield);
            }
        }};
}
}
