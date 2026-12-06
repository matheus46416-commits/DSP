#pragma once
#include "../InteractionManager.h"
#include <utility>

namespace dsp {
class ImmediateInteraction : public DemonInteraction {
    InteractionTrigger trigger;
    std::function<void(const InteractionContext &, const InteractionDemon &)> action;
public:
    ImmediateInteraction(QString species, double cooldown, InteractionTrigger trigger,
                         std::function<void(const InteractionContext &, const InteractionDemon &)> action)
        : trigger(std::move(trigger)), action(std::move(action)) {
        id = characterId = std::move(species);
        cooldownMs = cooldown;
    }
    bool canTrigger(const InteractionContext &c, const InteractionDemon &d) const override {
        return trigger(c, d);
    }
    InteractionPhase update(const InteractionContext &c, const InteractionDemon &d,
                            InteractionPhase, double) override {
        action(c, d);
        return InteractionPhase::Cooldown;
    }
};
}
