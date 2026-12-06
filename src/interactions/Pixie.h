#pragma once
#include "InteractionRule.h"

namespace dsp {
inline ImmediateInteraction pixieInteraction(InteractionManager &manager, QString species, int heal) {
    return composeRule(manager, {std::move(species), 9000, interactionTrigger::nearby(65), 65,
        {HealBehavior{heal}, ParticleBehavior{InteractionParticle::Kind::Aura, {0, -32}, .7, 0xff70ffe0}}});
}
}
