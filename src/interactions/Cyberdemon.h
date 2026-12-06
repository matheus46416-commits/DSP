#pragma once
#include "RangedAttack.h"

namespace dsp {
inline ImmediateInteraction cyberdemonInteraction(InteractionManager &manager) {
    return rangedAttack(manager, "Cyberdemon", 32, 1, 52, false, 0xffff6031);
}
}
