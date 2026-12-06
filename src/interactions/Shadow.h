#pragma once
#include "ImmediateInteraction.h"

namespace dsp {
inline ImmediateInteraction shadowInteraction(InteractionManager &manager) {
    auto interaction = ImmediateInteraction{"Shadow", 16000, interactionTrigger::cursorNear(15),
        [&manager](const InteractionContext &ctx, const InteractionDemon &actor) {
            const double duration = ctx.randomInclusive(2000, 3000) / 1000.;
            for (const auto &target : ctx.demons)
                if (target.available && target.id != actor.id)
                    ctx.applyEffect({InteractionEffect::Freeze, target.id, 0, 0, duration});
            manager.suspend(duration);
        }};
    interaction.priority = 110;
    return interaction;
}
}
