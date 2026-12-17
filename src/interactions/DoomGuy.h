#pragma once
#include "ImmediateInteraction.h"

namespace dsp {
inline ImmediateInteraction doomGuyInteraction(InteractionManager &manager) {
    return {"DoomMarine", 14000,
        [](const InteractionContext &ctx, const InteractionDemon &actor) {
            return std::count_if(ctx.demons.begin(), ctx.demons.end(), [&](const auto &target) {
                return target.available && target.doom && target.id != actor.id;
            }) >= 2;
        },
        [&manager](const InteractionContext &ctx, const InteractionDemon &actor) {
            for (const auto &target : ctx.demons) {
                if (!target.available || !target.doom || target.id == actor.id)
                    continue;
                ctx.applyEffect({InteractionEffect::Damage, target.id, 9, 15, 0., {}, false, "divine shot"});
                const QPointF delta = target.body.center() - actor.body.center();
                for (int i = 1; i <= 6; ++i)
                    manager.spawn({InteractionParticle::Kind::Ray,
                                   QPointF(actor.body.center()) + delta * (i / 6.), {}, .25, 0xffffb95c});
            }
        }};
}
}
