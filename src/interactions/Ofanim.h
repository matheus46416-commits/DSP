#pragma once
#include "InteractionRule.h"

namespace dsp {
inline ImmediateInteraction ofanimInteraction(InteractionManager &manager) {
    auto rule = composeRule(manager, {"Ofanim", 10500, interactionTrigger::nearby(14),
        14, {HorizontalPushBehavior{75, -18}}, 14, false, true,
        {ActorBurstBehavior{InteractionParticle::Kind::Flame, 16, -80, 80, -80, 80, .55, 0xffffa239}}});
    rule.priority = 5;
    rule.id = "Ofanim.Push";
    return rule;
}
}
