#pragma once
#include "Motion.h"

namespace dsp {
inline MotionInteraction mewtwoInteraction(InteractionManager &manager) {
    MotionInteraction interaction{"Mewtwo", 0, 3.3, interactionTrigger::cursorNear(48),
        [](const auto &, const auto &actor) { return &actor; },
        [&manager](const auto &ctx, const auto &actor, const auto &, double before, double now) {
            if (int(before * 5) != int(now * 5)) {
                InteractionParticle aura{InteractionParticle::Kind::Aura, actor.body.center(),{},.65,
                                         0xffffffff, std::max(60, actor.body.height())};
                aura.sprite = {"psychic",0,8,1,12.};
                aura.sprite.additive = true;
                manager.spawn(aura);
            }
            if (before < 3. && now >= 3.)
                ctx.applyEffect({InteractionEffect::DesktopIllusion,actor.id,0});
            // TODO_SPRITE: concentração e âncoras dos olhos por quadro.
        }, interactionTrigger::cursorNear(48), 3.};
    interaction.rearmWhen = interactionTrigger::negate(interactionTrigger::cursorNear(48));
    return interaction;
}
}
