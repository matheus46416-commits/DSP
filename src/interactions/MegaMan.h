#pragma once
#include "RangedAttack.h"

namespace dsp {
inline ImmediateInteraction megaManInteraction(InteractionManager &manager) {
    return rangedAttack(manager, "MegaMan", 14, 1, 0, false, 0xff6bdcff);
}
}
