#include "Service.h"
#include "interactions/Infection.h"
#include <QCursor>
#include <QPainter>
#include <algorithm>

namespace dsp {
void Service::applyInteractionDamage(const QString &id, int amount, bool area, qint64 now) {
    auto unit = manager.instances.find(id);
    if (unit == manager.instances.end() || unit->removing || unit->stats.hp <= 0)
        return;
    const auto *species = catalog.find(unit->species);
    if (!species) return;
    const int dealt = std::min(unit->stats.hp, amount);
    if (dealt <= 0) return;
    unit->stats.hp -= dealt;
    if (auto *window = windows.value(id))
        window->showImpact(dealt, false);
    interactions.publish({InteractionEventType::Damage, {}, id, dealt, area});
    if (!unit->stats.hp) {
        const auto *fallenWindow = windows.value(id);
        const auto center = fallenWindow ? fallenWindow->logicalVisualBounds().center() : QPoint();
        FallenDemon fallen{unit->species, unit->position, now + 8000, unit->position + center, *unit};
        interactionFallen.insert(id, std::move(fallen));
        unit->recalculate(*species);
        interactions.publish({InteractionEventType::Death, {}, id});
    }
    manager.playDamage(id);
    dirty = true;
}

void Service::advanceInteractionDamage(qint64 now) {
    for (const auto &id : pendingInteractionDamage.keys()) {
        const auto *window = windows.value(id);
        if (!demonsHidden && window && window->battleEffectInProgress())
            continue;
        const auto hit = pendingInteractionDamage.take(id);
        applyInteractionDamage(id, hit.amount, hit.area, now);
    }
}

void Service::dispatchInteractionEffect(const EffectRequest &effect, const InteractionContext &context,
                                        qint64 now, const std::function<void(const QString &)> &log) {
    if (effect.type == InteractionEffect::Revive) {
        const auto fallen = interactionFallen.constFind(effect.target);
        if (fallen != interactionFallen.cend()) {
            const auto id = manager.summon(fallen->species, fallen->position);
            if (!id.isEmpty()) {
                auto &revived = manager.instances[id];
                revived.levelsGained = fallen->snapshot.levelsGained;
                revived.experience = fallen->snapshot.experience;
                revived.chargedCreeper = fallen->snapshot.chargedCreeper;
                const auto *definition = catalog.find(fallen->species);
                if (definition) {
                    const auto maximum = revived.effectiveStats(*definition);
                    revived.stats = maximum;
                    revived.stats.mp = std::clamp(fallen->snapshot.stats.mp, 0, maximum.mp);
                }
                revived.revivalPending = true;
                interactionFallen.remove(effect.target);
                dirty = true;
            }
        }
        return;
    }
    auto unit = manager.instances.find(effect.target);
    if (unit == manager.instances.end() || unit->removing || unit->stats.hp <= 0)
        return;
    const auto *species = catalog.find(unit->species);
    if (!species)
        return;
    if (effect.type == InteractionEffect::Afterimage) {
        if (auto *window = windows.value(unit->id); window && !window->currentSprite.isNull()) {
            const auto body = window->logicalVisualBounds();
            QImage image = window->currentSprite.scaled(body.size(),Qt::KeepAspectRatio,Qt::FastTransformation);
            QPainter tint(&image);
            tint.setCompositionMode(QPainter::CompositionMode_SourceAtop);
            tint.fillRect(image.rect(),unit->species == "Shadow" ? QColor(255,42,28,130) : QColor(34,135,255,130));
            tint.end();
            InteractionParticle ghost{InteractionParticle::Kind::Trail,unit->position+body.center(),{},.25};
            ghost.snapshot = std::move(image);
            interactions.spawn(std::move(ghost));
        }
        return;
    }
    if (effect.type == InteractionEffect::DesktopIllusion) {
        applyDesktopIllusion();
        return;
    }
    if (effect.type == InteractionEffect::Carried || effect.type == InteractionEffect::Swallowed) {
        auto *window = windows.value(effect.target);
        if (window && window->isDragging())
            return;
        if (effect.duration <= 0.) {
            interactionStatuses.removeIf([&](auto it) {
                return it.key() == effect.target && it.value().type == effect.type;
            });
            return;
        }
    }
    if (effect.type == InteractionEffect::PlayAttack) {
        if (effect.variant == "ghast-mouth") {
            if (auto *window = windows.value(unit->id))
                window->ghastMouthOpen = true;
        } else {
            manager.play(unit->id, effect.variant == "hurt" ? "hurt" :
                effect.variant == "special_attack" ? "special_attack" : "attack");
        }
    } else if (effect.type == InteractionEffect::Lightning) {
        if (unit->chargeFromLightning(*species)) {
            log("Creeper tornou-se Charged Creeper.");
            if (auto *window = windows.value(unit->id))
                window->showBattleEffect("elec");
        }
    } else if (effect.type == InteractionEffect::Damage || effect.type == InteractionEffect::Heal) {
        const int lo = std::clamp(effect.minimum, 0, 100000);
        const int hi = std::clamp(effect.maximum, lo, 100000);
        int amount = context.randomInclusive(lo, hi);
        if (effect.type == InteractionEffect::Damage) {
            for (auto it = interactionStatuses.constFind(effect.target);
                 it != interactionStatuses.cend() && it.key() == effect.target; ++it)
                if (it.value().type == InteractionEffect::Defense) {
                    amount /= 2;
                    break;
                }
        }
        const int before = unit->stats.hp;
        if (effect.type == InteractionEffect::Damage) {
            if (amount > 0) {
                // Requests received during the same visual are combined; do
                // not restart its clock or let a new hit truncate the VFX.
                const QString id = unit->id;
                if (auto pending = pendingInteractionDamage.find(id); pending != pendingInteractionDamage.end()) {
                    pending->amount = std::min(100000, pending->amount + amount);
                    pending->area |= effect.area;
                } else if (auto *window = windows.value(id); window && !demonsHidden) {
                    window->showBattleEffect("impact", effect.variant);
                    pendingInteractionDamage.insert(id, {amount, effect.area});
                } else {
                    applyInteractionDamage(id, amount, effect.area, now);
                }
            }
        } else {
            unit->stats.hp = std::clamp(before + amount, 0, unit->maxHp(*species));
            if (before != unit->stats.hp && !pendingInteractionDamage.contains(unit->id))
                if (auto *window = windows.value(unit->id))
                    window->showBattleEffect("heal");
        }
    } else if (effect.type == InteractionEffect::Teleport ||
               effect.type == InteractionEffect::Knockback ||
               effect.type == InteractionEffect::Attract) {
        if (auto *window = windows.value(effect.target); window &&
            (window->isDragging() ||
             (effect.variant != "sandbag-kick" &&
              window->mask().contains(window->mapFromGlobal(QCursor::pos())))))
            return;
        const QPoint destination = effect.type == InteractionEffect::Teleport ?
            unit->position + effect.position : effect.position;
        unit->position = effect.variant == "sandbag-kick" ? destination :
            OverlayWidget::constrainPosition(destination, nullptr, species->viewportScale);
    } else if (effect.duration > 0 && effect.duration <= 60.) {
        if (effect.type == InteractionEffect::Infection &&
            (undead(unit->species) || infectionImmunity.value(unit->id) > now))
            return;
        if (effect.type == InteractionEffect::Defense || effect.type == InteractionEffect::Grow) {
            if (auto *window = windows.value(unit->id))
                window->showBattleEffect(effect.type == InteractionEffect::Defense ? "rakukaja" : "tarukaja");
        }
        const qint64 expiry = now + qRound64(effect.duration * 1000.);
        auto it = interactionStatuses.find(effect.target);
        while (it != interactionStatuses.end() && it.key() == effect.target &&
               it.value().type != effect.type)
            ++it;
        if (it != interactionStatuses.end() && it.key() == effect.target)
            it.value().expires = std::max(it.value().expires, expiry);
        else
            interactionStatuses.insert(effect.target, {effect.type, expiry, effect.variant});
    } else {
        return;
    }
    dirty = true;
}
} // namespace dsp
