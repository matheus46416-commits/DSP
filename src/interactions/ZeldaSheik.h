#pragma once
#include "ImmediateInteraction.h"

namespace dsp {
inline ImmediateInteraction disguiseInteraction(InteractionManager &manager, QString species) {
    const QString replacement = species == "Zelda" ? "Sheik" : "Zelda";
    return {std::move(species), 12000, interactionTrigger::cursorNear(18),
        [&manager, replacement](const auto &ctx, const auto &actor) {
            for (int i = 0; i < 12; ++i)
                manager.spawn({InteractionParticle::Kind::Smoke, actor.body.center(),
                               QPointF((i - 6) * 14, -44), .45, 0xffc9c8e5});
            EffectRequest effect{InteractionEffect::Disguise, actor.id};
            effect.variant = replacement;
            effect.duration = 4.;
            ctx.applyEffect(effect);
        }};
}
}
