#pragma once
#include "RangedAttack.h"

namespace dsp {
inline ImmediateInteraction revenantInteraction(InteractionManager &manager) {
    return rangedAttack(manager, "Revenant", 25, 1, 0, true, 0xfff8ca75);
}
}
