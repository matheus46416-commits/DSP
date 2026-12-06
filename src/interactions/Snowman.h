#pragma once
#include "InteractionRule.h"

namespace dsp {
inline ImmediateInteraction snowmanInteraction(InteractionManager &manager) {
    return composeRule(manager, {"Snowman", 12000,
        interactionTrigger::all({interactionTrigger::cursorNear(95), interactionTrigger::cursorIdle(2.)}),
        0, {}, -1, false, false, {WorkAreaSnowBehavior{}}});
}
}
