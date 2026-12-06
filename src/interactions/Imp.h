#pragma once
#include "RangedAttack.h"

namespace dsp {
inline ImmediateInteraction impInteraction(InteractionManager &manager) {
    return rangedAttack(manager, "Imp", 17, 1, 0, false, 0xffff7940, true);
}
}
