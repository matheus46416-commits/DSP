#pragma once
#include "InteractionRule.h"

namespace dsp {
inline bool ghostSpecies(const QString &species) {
    return species == "Poltergeist" || species == "Poltergeist2D" || species == "Spectre";
}

inline ImmediateInteraction ghostInteraction(InteractionManager &manager, QString species,
                                            unsigned color) {
    return composeRule(manager, {std::move(species), 11000, interactionTrigger::cursorNear(42),
        0, {}, -1, false, false, {CursorTrailBehavior{color}}});
}
}
