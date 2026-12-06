#pragma once
#include "InteractionRule.h"

namespace dsp {
inline ImmediateInteraction frostInteraction(InteractionManager &manager, QString species,
                                            double seconds, unsigned color) {
    InteractionRule rule{std::move(species), 8500, interactionTrigger::any({
        interactionTrigger::cursorNear(32), interactionTrigger::nearby(60)}),
        0, {StatusBehavior{InteractionEffect::Freeze, seconds}}};
    rule.excludeDragging = true;
    rule.nearest = NearestTarget{100};
    rule.afterTargets = {IceMarkerBehavior{color}, ActorSnowBehavior{color}};
    return composeRule(manager, std::move(rule));
}
}
