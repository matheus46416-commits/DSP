#include "InteractionManager.h"
#include <utility>
#include <QScopedValueRollback>
#include <cmath>
#include <QLineF>
#ifdef Q_OS_WIN
#include <qt_windows.h>
#elif defined(Q_OS_LINUX)
#include <QCoreApplication>
#include <QGuiApplication>
#include <QLibrary>
#endif

namespace dsp {
namespace interactionTrigger {
InteractionTrigger cursorNear(int distance) {
    return [distance](const auto &c, const auto &d) {
        return d.body.adjusted(-distance, -distance, distance, distance).contains(c.cursor);
    };
}
InteractionTrigger cursorIdle(double seconds) {
    return [seconds](const auto &c, const auto &) { return c.cursorIdle >= seconds; };
}
InteractionTrigger cursorSpeed(double threshold) {
    return [threshold](const auto &c, const auto &) { return c.cursorSpeed >= threshold; };
}
InteractionTrigger event(InteractionEventType type) {
    return [type](const auto &c, const auto &d) {
        return std::any_of(c.events.begin(), c.events.end(), [&](const auto &e) {
            return e.type == type && (e.actor == d.id || e.target == d.id || e.target.isEmpty());
        });
    };
}
InteractionTrigger nearby(int distance, QString species) {
    return [distance, species = std::move(species)](const auto &c, const auto &d) {
        return std::any_of(c.demons.begin(), c.demons.end(), [&](const auto &x) {
            return x.available && x.id != d.id && (species.isEmpty() || x.species == species) &&
                   d.body.adjusted(-distance, -distance, distance, distance).intersects(x.body);
        });
    };
}
InteractionTrigger sameHeight(QString species) {
    return [species = std::move(species)](const auto &c, const auto &d) {
        return std::any_of(c.demons.begin(), c.demons.end(), [&](const auto &x) {
            return x.available && x.id != d.id && (species.isEmpty() || x.species == species) &&
                   x.body.top() <= d.body.bottom() && x.body.bottom() >= d.body.top();
        });
    };
}
InteractionTrigger count(int minimum, QString species) {
    return [minimum, species = std::move(species)](const auto &c, const auto &) {
        return std::count_if(c.demons.begin(), c.demons.end(), [&](const auto &x) {
            return x.available && (species.isEmpty() || x.species == species);
        }) >= minimum;
    };
}
InteractionTrigger all(std::vector<InteractionTrigger> rules) {
    return [rules = std::move(rules)](const auto &c, const auto &d) {
        return std::all_of(rules.begin(), rules.end(), [&](const auto &rule) { return rule(c, d); });
    };
}
InteractionTrigger any(std::vector<InteractionTrigger> rules) {
    return [rules = std::move(rules)](const auto &c, const auto &d) {
        return std::any_of(rules.begin(), rules.end(), [&](const auto &rule) { return rule(c, d); });
    };
}
InteractionTrigger negate(InteractionTrigger rule) {
    return [rule = std::move(rule)](const auto &c, const auto &d) { return !rule(c, d); };
}
}

InteractionManager::InteractionManager() {
    instances.reserve(32);
    events.reserve(128);
    nextEvents.reserve(128);
}
void InteractionManager::add(DemonInteraction &definition) {
    if (std::any_of(definitions.begin(), definitions.end(), [&](auto *d) { return d->id == definition.id; }))
        return;
    definitions.push_back(&definition);
    std::stable_sort(definitions.begin(), definitions.end(),
                     [](auto *a, auto *b) { return a->priority > b->priority; });
}
void InteractionManager::publish(InteractionEvent event) {
    if (nextEvents.size() < 128)
        nextEvents.push_back(std::move(event));
}
bool InteractionManager::reflectAt(QPoint position) {
    if (suspendedFor > 0.)
        return false;
    for (auto &shot : projectiles) {
        if (shot.remaining <= 0. || !shot.reflectable ||
            (shot.position.toPoint() - position).manhattanLength() > 10)
            continue;
        shot.target = shot.actor;
        shot.homing = true;
        shot.gravity = 0.;
        shot.reflectable = false;
        shot.remaining = 2.;
        return true;
    }
    return false;
}
bool InteractionManager::launch(InteractionProjectile projectile) {
    const auto slot = std::find_if(projectiles.begin(), projectiles.end(),
                                   [](const auto &p) { return p.remaining <= 0; });
    if (slot == projectiles.end() || projectile.remaining <= 0)
        return false;
    *slot = std::move(projectile);
    return true;
}
bool InteractionManager::spawn(InteractionParticle particle) {
    if (particle.remaining <= 0)
        return false;
    auto slot = std::find_if(particles.begin(), particles.end(), [](const auto &p) { return p.remaining <= 0; });
    if (slot == particles.end())
        slot = std::min_element(particles.begin(), particles.end(),
                                [](const auto &a, const auto &b) { return a.order < b.order; });
    particle.visualOffset += particleOriginOffset;
    particle.order = ++particleOrder;
    *slot = std::move(particle);
    return true;
}
bool InteractionManager::isActive(const QString &actor) const {
    return std::any_of(instances.begin(), instances.end(), [&](const auto &instance) {
        return instance.actor == actor && instance.phase != InteractionPhase::Cooldown;
    });
}
std::size_t InteractionManager::activeCount() const {
    return std::count_if(instances.begin(), instances.end(),
                         [](const auto &i) { return i.phase != InteractionPhase::Cooldown; });
}
void InteractionManager::finish(Instance &i, std::optional<InteractionCancel> reason) {
    if (i.phase == InteractionPhase::Cooldown)
        return;
    i.phase = InteractionPhase::Cooldown;
    i.remaining = std::max(1., i.definition->cooldownMs);
    const InteractionEvent event{reason ? InteractionEventType::Cancelled : InteractionEventType::Ended, i.actor, {}};
    if (reason) {
        i.definition->cancel(i.actor, *reason);
        if (onInteractionCancel)
            onInteractionCancel(event);
    } else {
        i.definition->end(i.actor);
        if (onInteractionEnd)
            onInteractionEnd(event);
    }
    publish(event);
}
void InteractionManager::cancelCharacter(const QString &species) {
    for (auto &instance : instances)
        if (instance.definition->characterId == species)
            finish(instance, InteractionCancel::Disabled);
}

void InteractionManager::cancelAll(InteractionCancel reason) {
    for (auto &i : instances)
        finish(i, reason);
    std::erase_if(instances, [](const auto &i) { return i.definition->cooldownMs <= 0.; });
    for (auto *definition : definitions)
        definition->reset();
    suspendedFor = 0;
    events.clear();
    nextEvents.clear();
    for (auto &particle : particles) {
        particle.remaining = 0;
        particle.snapshot = QImage{};
    }
    for (auto &projectile : projectiles)
        projectile.remaining = 0;
}
void InteractionManager::tick(InteractionContext context, double dt, bool enabled, bool inBattle,
                              int limit, const std::function<bool(const QString &)> &allowed) {
    if (!enabled || inBattle) {
        cancelAll(enabled ? InteractionCancel::Battle : InteractionCancel::Disabled);
        return;
    }
    dt = std::max(0., dt);
    const bool suspended = suspendedFor > 0;
    suspendedFor = std::max(0., suspendedFor - dt);
    const double step = suspended ? 0. : dt;
    events.swap(nextEvents);
    nextEvents.clear();
    context.events = events;
    for (auto &i : instances) {
        const auto *d = context.find(i.actor);
        if (!d || !d->available) {
            finish(i, InteractionCancel::Removed);
            i.remaining = 0;
        } else if (i.phase == InteractionPhase::Cooldown) {
            if (i.definition->rearmWhen) {
                if (i.definition->rearmWhen(context, *d))
                    i.remaining = 0.;
            } else {
                i.remaining -= step * 1000.;
            }
        } else if (!allowed(d->species)) {
            finish(i, InteractionCancel::Disabled);
        } else if (d->dragging && i.definition->cancelOnDrag) {
            finish(i, InteractionCancel::Drag);
        } else if (!suspended && suspendedFor <= 0) {
            const QScopedValueRollback<QPointF> origin(particleOriginOffset, d->effectOffset);
            const auto phase = i.definition->update(context, *d, i.phase, dt);
            if (phase == InteractionPhase::Cooldown || phase == InteractionPhase::Idle)
                finish(i, std::nullopt);
            else
                i.phase = phase;
        }
    }
    std::erase_if(instances, [](const auto &i) {
        return i.phase == InteractionPhase::Cooldown && i.remaining <= 0;
    });
    if (suspended || suspendedFor > 0)
        return;
    for (auto *definition : definitions) {
        int running = int(std::count_if(instances.begin(), instances.end(), [&](const auto &i) {
            return i.definition == definition && i.phase != InteractionPhase::Cooldown;
        }));
        for (const auto &d : context.demons) {
            if (running >= definition->maxConcurrent || int(activeCount()) >= limit || instances.size() >= 32)
                break;
            if (!d.available || d.species != definition->characterId || !allowed(d.species) ||
                (d.dragging && definition->cancelOnDrag) ||
                std::any_of(instances.begin(), instances.end(), [&](const auto &i) { return i.actor == d.id && (i.definition == definition || i.phase != InteractionPhase::Cooldown); }) ||
                !definition->canTrigger(context, d))
                continue;
            instances.push_back({d.id, definition, InteractionPhase::Armed});
            {
                const QScopedValueRollback<QPointF> origin(particleOriginOffset, d.effectOffset);
                definition->start(context, d);
            }
            const InteractionEvent event{InteractionEventType::Started, d.id, {}};
            if (onInteractionStart)
                onInteractionStart(event);
            publish(event);
            ++running;
        }
    }
    // Resolve o encontro dos dois projéteis antes de aplicar o dano de qualquer um.
    using Element = InteractionProjectile::Element;
    for (auto &fire : projectiles) {
        if (fire.remaining <= 0 || fire.element != Element::Fire)
            continue;
        const auto *caster = context.find(fire.actor);
        if (!caster || !caster->available || caster->dragging || !allowed(caster->species))
            continue;
        for (auto &water : projectiles) {
            if (water.remaining <= 0 || water.element != Element::Water)
                continue;
            const auto *other = context.find(water.actor);
            if (!other || !other->available || other->dragging || !allowed(other->species))
                continue;
            const QPointF delta = fire.position - water.position;
            const QPointF velocity = fire.velocity - water.velocity;
            const double speed2 = QPointF::dotProduct(velocity, velocity);
            const double window = std::min({dt, fire.remaining, water.remaining});
            const double closest = speed2 > 0.
                ? std::clamp(-QPointF::dotProduct(delta, velocity) / speed2, 0., window) : 0.;
            const QPointF gap = delta + velocity * closest;
            if (QPointF::dotProduct(gap, gap) > 64.)
                continue;
            const QPointF steam = (fire.position + water.position +
                                   (fire.velocity + water.velocity) * closest) / 2.;
            for (int i = 0; i < 7; ++i)
                spawn({InteractionParticle::Kind::Smoke, steam, QPointF((i - 3) * 10, -35), .55, 0xffc6e2ee});
            fire.remaining = water.remaining = 0.;
            break;
        }
    }
    for (auto &shot : projectiles) {
        if (shot.remaining <= 0)
            continue;
        const auto *owner = context.find(shot.actor);
        const auto *target = context.find(shot.target);
        if ((!shot.hitAlongPath && (!owner || !owner->available || owner->dragging || !allowed(owner->species))) ||
            (!shot.target.isEmpty() && (!target || !target->available))) {
            shot.remaining = 0;
            continue;
        }
        if (shot.showAtOrigin) {
            shot.showAtOrigin = false;
            continue;
        }
        if (shot.homing && target) {
            const QPointF delta = target->body.center() - shot.position;
            const double distance = std::hypot(delta.x(), delta.y());
            const double speed = std::hypot(shot.velocity.x(), shot.velocity.y());
            if (distance > 0.)
                shot.velocity = delta * (speed / distance);
        }
        // Subpassos evitam atravessar o alvo quando o quadro demora.
        const double movement = std::min(shot.remaining, dt);
        shot.remaining -= movement;
        const double previousAge = shot.age;
        shot.age += movement;
        if (shot.sprite.id == "fireball" && int(previousAge*15) != int(shot.age*15)) {
            InteractionParticle smoke{InteractionParticle::Kind::Smoke,shot.position,{},.4};
            smoke.sprite = {"smoke",0,4,2,10.};
            spawn(smoke);
        }
        const QPointF acceleration(0.,shot.gravity);
        const QPointF travel = shot.velocity * movement + acceleration * (.5 * movement * movement);
        shot.velocity += acceleration * movement;
        const int steps = std::max(1, int(std::ceil(std::hypot(travel.x(), travel.y()) / 4.)));
        const QPointF stride = travel / steps;
        for (int i = 0; i <= steps; ++i) {
            if (!target && (shot.gravity > 0. || shot.hitAlongPath))
                for (const auto &candidate : context.demons)
                    if (candidate.available && candidate.id != shot.actor &&
                        candidate.body.contains(shot.position.toPoint())) {
                        target = &candidate;
                        break;
                    }
            if (target && target->body.contains(shot.position.toPoint())) {
                const QString visual = shot.sprite.id == "caco-fireball" ? "agilao" :
                    shot.element == InteractionProjectile::Element::Fire ? "agi" :
                    shot.element == InteractionProjectile::Element::Water ? "wet wind" : "divine shot";
                if (context.applyEffect)
                    context.applyEffect({InteractionEffect::Damage, target->id, shot.damage, shot.damage, 0., {}, shot.radius > 0, visual});
                if (shot.radius > 0) {
                    const QRect impact(shot.position.toPoint() - QPoint(shot.radius, shot.radius),
                                       QSize(shot.radius * 2 + 1, shot.radius * 2 + 1));
                    for (const auto &nearby : context.demons)
                        if (context.applyEffect && nearby.available && nearby.id != shot.actor &&
                            nearby.id != shot.target && impact.intersects(nearby.body))
                            context.applyEffect({InteractionEffect::Damage, nearby.id, shot.damage / 2, shot.damage / 2, 0., {}, true, visual});
                }
                spawn({InteractionParticle::Kind::Spark, shot.position, {}, .22, shot.color});
                shot.remaining = 0;
                break;
            }
            if (i < steps)
                shot.position += stride;
        }
    }
    for (auto &particle : particles) {
        if (particle.remaining > 0) {
            particle.remaining -= dt;
            particle.age += dt;
            particle.position += particle.velocity * dt;
            if (particle.remaining <= 0)
                particle.snapshot = QImage{};
        }
    }
}

#ifdef Q_OS_LINUX
namespace {
struct X11WindowControl {
    QLibrary library{"X11", 6};
    template <typename T> T function(const char *name) {
        return reinterpret_cast<T>(library.resolve(name));
    }
    using Window = unsigned long;
    Window (*root)(Display *) = function<decltype(root)>("XDefaultRootWindow");
    int (*screen)(Display *) = function<decltype(screen)>("XDefaultScreen");
    Window (*atom)(Display *, const char *, int) = function<decltype(atom)>("XInternAtom");
    int (*property)(Display *, Window, Window, long, long, int, Window, Window *,
                    int *, unsigned long *, unsigned long *, unsigned char **) =
        function<decltype(property)>("XGetWindowProperty");
    int (*release)(void *) = function<decltype(release)>("XFree");
    int (*iconify)(Display *, Window, int) = function<decltype(iconify)>("XIconifyWindow");
    int (*flush)(Display *) = function<decltype(flush)>("XFlush");

    Window read(Display *display, Window window, const char *name, Window expectedType) {
        if (!atom || !property || !release)
            return 0;
        const auto key = atom(display, name, 1);
        if (!key)
            return 0;
        Window type = 0;
        int format = 0;
        unsigned long count = 0, remaining = 0;
        unsigned char *data = nullptr;
        const auto result = property(display, window, key, 0, 1, 0, expectedType, &type,
                                     &format, &count, &remaining, &data);
        const auto value = result == 0 && type == expectedType && format == 32 && count == 1 && data
            ? *reinterpret_cast<const Window *>(data) : 0;
        if (data)
            release(data);
        return value;
    }
};
X11WindowControl &x11() {
    static X11WindowControl control;
    return control;
}
Display *x11Display() {
    const auto *native = qGuiApp ? qGuiApp->nativeInterface<QNativeInterface::QX11Application>() : nullptr;
    return native ? native->display() : nullptr;
}
} // namespace
#endif

quintptr DesktopActions::foregroundWindow() {
#ifdef Q_OS_WIN
    return reinterpret_cast<quintptr>(GetForegroundWindow());
#elif defined(Q_OS_LINUX)
    auto *display = x11Display();
    auto &control = x11();
    // The core X11 atom WINDOW has protocol ID 33.
    return display && control.root ? control.read(display, control.root(display), "_NET_ACTIVE_WINDOW", 33) : 0;
#else
    return 0;
#endif
}
bool DesktopActions::requestMinimizeActiveWindow(bool allowed) {
#ifdef Q_OS_WIN
    const auto window = reinterpret_cast<HWND>(foregroundWindow());
    return allowed && window && window != GetDesktopWindow() && window != GetShellWindow() &&
           !IsIconic(window) && ShowWindowAsync(window, SW_MINIMIZE);
#elif defined(Q_OS_LINUX)
    if (!allowed)
        return false;
    auto *display = x11Display();
    const auto window = foregroundWindow();
    auto &control = x11();
    if (!display || !window || !control.iconify || !control.flush || !control.screen ||
        control.read(display, window, "_NET_WM_PID", 6) == quintptr(QCoreApplication::applicationPid()))
        return false;
    const bool requested = control.iconify(display, window, control.screen(display));
    control.flush(display);
    return requested;
#else
    Q_UNUSED(allowed);
    return false;
#endif
}
}
