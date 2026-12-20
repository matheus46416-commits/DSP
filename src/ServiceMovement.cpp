#include "Service.h"
#include "WanderPolicy.h"
#include <QApplication>
#include <QCursor>
#include <QScreen>
#include <algorithm>
#include <cmath>

namespace dsp {
bool Service::wanderBlocked() const {
    return interactionPresentationActive() || mode == "command" || mode == "move";
}

void Service::crashAction(const QString &id, const QString &action) {
    auto unit = manager.instances.find(id);
    if (unit == manager.instances.end() || unit->species != "Crash" || unit->removing || paused || wanderBlocked())
        return;
    auto prefs = config.values["crash"].toObject();
    if (action == "follow" || action == "floor" || action == "autonomous") {
        const auto key = action == "hide" ? QStringLiteral("hidden") : action;
        prefs[key] = !prefs.value(key).toBool(key == "autonomous");
    } else if (action.startsWith("skin-")) {
        prefs["skin"] = action.mid(5);
    } else if (action.startsWith("size-")) {
        prefs["size"] = std::clamp(action.mid(5).toInt(), 0, 3);
    } else {
        auto &motion = crashMotion[id];
        motion.destination.reset();
        if (action == "stretch")
            motion.sleeping = false;
        motion.run = action == "run" || action == "come";
        if (action == "walk" || action == "run" || action == "come") {
            unit->manuallyPlaced = false;
            const int x = unit->position.x();
            motion.destination = action == "come" ? QCursor::pos().x() - 140 :
                x + (QRandomGenerator::global()->bounded(2) ? 210 : -210);
            manager.play(id, "idle");
        } else if (action == "jump") {
            unit->manuallyPlaced = false;
            motion.position = unit->position;
            motion.velocity = {0, -440};
            motion.flying = true;
            manager.play(id, "jump");
        } else if (action == "stand") {
            prefs["follow"] = false;
            prefs["autonomous"] = false;
            manager.play(id, "idle");
        } else {
            manager.play(id, action);
        }
    }
    config.values["crash"] = prefs;
    dirty = true;
}

bool Service::tickCrash(DemonInstance &unit, OverlayWidget *window, const QRect &bounds, double dt) {
    auto &motion = crashMotion[unit.id];
    unit.wanderClip.clear();
    unit.pet.velocity = {};
    if (wanderBlocked() || unit.removing) {
        motion.flying = false;
        motion.destination.reset();
        return true;
    }
    const auto prefs = config.values["crash"].toObject();
    if (!window || unit.age < 1.6)
        return true;
    if (window->isDragging()) {
        unit.wanderClip = "held";
        return true;
    }
    if (!motion.arrived) {
        motion.arrived = true;
        motion.position = unit.position;
        motion.velocity = {};
        motion.flying = motion.position.y() < bounds.bottom();
    }
    if (motion.flying) {
        motion.velocity.ry() += 1150. * dt;
        motion.position += motion.velocity * dt;
        const double low = bounds.left(), high = std::max(bounds.left(), bounds.right());
        if (motion.position.x() < low || motion.position.x() > high) {
            motion.position.setX(std::clamp(motion.position.x(), low, high));
            motion.velocity.rx() *= -.65;
        }
        if (motion.position.y() < bounds.top()) {
            motion.position.setY(bounds.top());
            motion.velocity.ry() = std::abs(motion.velocity.y()) * .45;
        }
        if (motion.position.y() >= bounds.bottom() && motion.velocity.y() >= 0) {
            motion.position.setY(bounds.bottom());
            motion.flying = false;
            manager.play(unit.id, "land");
        } else if (unit.animation.state() != "jump") {
            unit.wanderClip = "fall";
        }
        unit.position = motion.position.toPoint();
        unit.pet.velocity = motion.velocity;
        dirty = true;
        return true;
    }
    unit.position.setY(bounds.bottom());
    if (unit.animation.state() == "sleep")
        motion.sleeping = true;
    if (unit.animation.state() != "idle")
        return true;
    if (motion.sleeping) {
        motion.sleeping = false;
        manager.play(unit.id, "stretch");
        return true;
    }
    const bool follow = prefs.value("follow").toBool();
    if (follow)
        motion.destination = QCursor::pos().x() - window->width() / 2;
    if (motion.destination) {
        const int target = std::clamp(*motion.destination, bounds.left(), std::max(bounds.left(), bounds.right()));
        const int dx = target - unit.position.x();
        if (std::abs(dx) < (follow ? 15 : 4))
            motion.destination.reset();
        else {
            const int speed = motion.run || (follow && std::abs(dx) > 180) ? 180 : 85;
            const int shift = std::min(std::abs(dx), std::max(1, qRound(speed * dt))) * (dx < 0 ? -1 : 1);
            unit.position.rx() += shift;
            unit.pet.velocity.setX(dx < 0 ? -speed : speed);
            unit.wanderClip = speed > 100 ? "run" : "walk";
            dirty = true;
            return true;
        }
    }
    if (prefs.value("autonomous").toBool(true) && unit.wander && config.values["wander"].toBool(true) &&
        QRandomGenerator::global()->generateDouble() < dt * .25) {
        const QStringList choices{"walk", "run", "sit", "sleep", "wave", "jump", "spin"};
        crashAction(unit.id, choices[QRandomGenerator::global()->bounded(int(choices.size()))]);
    }
    return true;
}

void Service::tickWander(double dt) {
    const auto global = config.values["wander"].toBool(true);
    auto &rng = *QRandomGenerator::global();
    for (auto &unit : manager.instances) {
        const auto *definition = catalog.find(unit.species);
        auto *window = windows.value(unit.id);
        const bool dragging = window && window->isDragging();
        if (dragging) {
            unit.pet.velocity = {};
            unit.wanderClip.clear();
            continue;
        }
        const auto footprint = OverlayWidget::spawnBounds(definition->viewportScale);
        const auto *screen = QGuiApplication::screenAt(unit.position + footprint.center());
        if (!screen)
            screen = QGuiApplication::primaryScreen();
        if (!screen)
            continue;
        const auto area = desktopGroundArea(screen->availableGeometry(),screen->geometry());
        QRect bounds(QPoint(area.left() - footprint.left(), area.top() - footprint.top()),
                     QPoint(area.right() - footprint.right(), area.bottom() - footprint.bottom()));
        // Grounded models must leave space for the HP/SP block below their
        // actual feet. The nominal footprint alone is too short for tall GLBs.
        if (!definition->airborne && window) {
            const int foot = window->logicalVitalsFoot(unit.manuallyPlaced);
            if (foot >= 0) {
                bounds.setBottom(hudSafeGround(bounds, area.bottom(), foot));
            }
        }
        if (!unit.manuallyPlaced && unit.species == "Crash") {
            QRect crashBounds=bounds;
            if (!config.values["crash"].toObject().value("floor").toBool()) {
                const int workBottom=screen->availableGeometry().bottom();
                const int foot=window ? window->logicalVitalsFoot() : -1;
                if (foot>=0) crashBounds.setBottom(hudSafeGround(bounds,workBottom,foot));
                else crashBounds.setBottom(std::max(bounds.top(),workBottom-footprint.bottom()));
            }
            if (tickCrash(unit,window,crashBounds,dt)) continue;
        }
        if (unit.age < 1.6 || (window && (!window->targetHeightReady() || !window->summonFinished()))) continue;
        const auto previous = unit.position;
        const auto action = unit.animation.state();

        bool immobilized = false;
        double speedMultiplier = 1.;
        for (auto it = interactionStatuses.constFind(unit.id);
             it != interactionStatuses.cend() && it.key() == unit.id; ++it) {
            const auto type = it.value().type;
            if (type == InteractionEffect::Slow)
                speedMultiplier = .55;
            immobilized |= type == InteractionEffect::Freeze || type == InteractionEffect::Stun ||
                           type == InteractionEffect::Faint || type == InteractionEffect::Carried ||
                           type == InteractionEffect::Swallowed;
        }
        if (window && (window->carryMotionOwned || window->heldHurt || window->endermanHolding)) {
            unit.pet.velocity={}; unit.wanderClip.clear(); continue;
        }
        // Also correct manually placed characters below the safe ground.
        // Do not fight dragging, battle movement or another interaction.
        if (!definition->airborne && unit.position.y() > bounds.bottom() &&
            !immobilized && !(window && window->endermanHolding) &&
            !wanderBlocked() && !interactions.isActive(unit.id) && !unit.removing && unit.age >= 1.6)
            unit.position.setY(approachGround(unit.position.y(),bounds.bottom(),dt));
        const bool hovered = window && window->visualShape().contains(window->mapFromGlobal(QCursor::pos()));
        const auto policy = wanderPolicy(bounds, unit.position, definition->airborne,
            unit.manuallyPlaced, dragging,
            immobilized || (window && window->endermanHolding) || wanderBlocked() ||
                interactions.isActive(unit.id) || unit.removing || unit.age < 1.6,
            hovered || action != "idle", global && unit.wander);
        if (!policy.update) {
            unit.pet.velocity = {};
            unit.wanderClip.clear();
            continue;
        }
        const bool blocked = policy.blocked;
        if (!definition->airborne && unit.position.y()>bounds.bottom()) continue;
        unit.pet.advance(unit.position, policy.bounds, definition->airborne, policy.walk, blocked,
                         (unit.species == "Snowman" ? 70. : WanderState::speedFor(unit.effectiveStats(*definition).speed)) * speedMultiplier, dt, rng,
                         [&](QPoint candidate) {
            const auto next = footprint.translated(candidate);
            for (const auto &other : manager.instances) {
                if (other.id == unit.id || other.removing)
                    continue;
                const auto occupied = OverlayWidget::spawnBounds(catalog.find(other.species)->viewportScale)
                    .translated(other.position);
                const auto oldOverlap = occupied.intersected(footprint.translated(previous));
                const auto newOverlap = occupied.intersected(next);
                if (newOverlap.width() * newOverlap.height() > oldOverlap.width() * oldOverlap.height())
                    return true;
            }
            return false;
        });
        if (unit.position != previous)
            dirty = true;

        QString clip = "idle";
        QStringList candidates;
        if (!blocked && unit.pet.phase == WanderState::Falling)
            candidates << "fall";
        else if (!blocked && unit.pet.phase != WanderState::Paused) {
            if (definition->airborne)
                candidates << "fly" << "float";
            else if (!unit.pet.velocity.isNull())
                candidates << "walk" << "run";
        }
        for (const auto &candidate : candidates)
            if (definition->animations.contains(candidate)) {
                clip = candidate;
                break;
            }
        unit.wanderClip = clip;
        if (unit.species == "Snowman" && !blocked && global && unit.wander &&
            unit.pet.phase == WanderState::Resting && rng.generateDouble() < dt * .22) {
            const double choice = rng.generateDouble();
            manager.play(unit.id, choice < .6 ? "sit" : choice < .84 ? "wave" : "dance");
        }
    }
}

} // namespace dsp
