#pragma once
#include "RangedAttack.h"

namespace dsp {
inline ImmediateInteraction mancubusInteraction(InteractionManager &manager) {
    return rangedAttack(manager, "Mancubus", 19, 2, 0, false, 0xffffa441);
}
}
