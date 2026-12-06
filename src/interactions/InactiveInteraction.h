#pragma once
#include "../InteractionManager.h"
#include <utility>

namespace dsp {
// Ponto de extensão para espécies às quais a especificação ainda não deu um gatilho.
class InactiveInteraction final : public DemonInteraction {
public:
    explicit InactiveInteraction(QString species) {
        id = characterId = std::move(species);
    }
    bool canTrigger(const InteractionContext &, const InteractionDemon &) const override { return false; }
    InteractionPhase update(const InteractionContext &, const InteractionDemon &,
                            InteractionPhase, double) override { return InteractionPhase::Idle; }
};
}
