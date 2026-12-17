#pragma once

#include <QRect>
#include <QImage>
#include <QString>
#include <algorithm>
#include <array>
#include <functional>
#include <optional>
#include <span>
#include <vector>
#include <utility>

namespace dsp {
enum class InteractionPhase { Idle, Armed, Running, Finishing, Cooldown };
enum class InteractionEventType { Started, Ended, Cancelled, Click, DoubleClick, DragStart, DragEnd, Damage, Death, Explosion, Capture, Rescue };
enum class InteractionCancel { Disabled, Battle, Drag, Removed, Shutdown };
enum class InteractionEffect { Damage, Heal, Defense, Slow, Freeze, Faint, Poison, Burn,
                               Knockback, Teleport, Attract, Stun, Infection, Revive, Grow, Disguise, Lightning, PlayAttack, Carried, Swallowed, DesktopIllusion, Afterimage };

struct InteractionEvent {
    InteractionEventType type;
    QString actor, target;
    int amount = 0;
    bool area = false;
};
struct EffectRequest {
    InteractionEffect type;
    QString target;
    int minimum = 0, maximum = 0;
    double duration = 0;
    QPoint position;
    bool area = false;
    QString variant;
};
struct InteractionDemon {
    QString id, species;
    QRect body;
    bool dragging = false, available = true, doom = false, weak = false, infected = false, charged = false, held = false, facesRight = true;
    std::optional<QPoint> mouth;
    QPointF effectOffset;
    QString animation = QStringLiteral("idle");
    quint64 animationRevision = 0;
};
struct InteractionFallen { QString id, species; QPoint position; };
struct InteractionContext {
    std::span<const InteractionDemon> demons;
    std::span<const QRect> monitors, workAreas;
    QPoint cursor;
    double cursorSpeed = 0, cursorIdle = 0;
    quintptr foregroundWindow = 0;
    std::span<const InteractionEvent> events;
    std::function<int(int, int)> randomInclusive;
    std::function<void(const EffectRequest &)> applyEffect;

    std::span<const InteractionFallen> fallen;
    double intensity = 1.;

    const InteractionDemon *find(const QString &id) const {
        const auto it = std::find_if(demons.begin(), demons.end(), [&](const auto &d) { return d.id == id; });
        return it == demons.end() ? nullptr : &*it;
    }
};

using InteractionTrigger = std::function<bool(const InteractionContext &, const InteractionDemon &)>;
namespace interactionTrigger {
InteractionTrigger cursorNear(int distance);
InteractionTrigger cursorIdle(double seconds);
InteractionTrigger cursorSpeed(double threshold);
InteractionTrigger event(InteractionEventType type);
InteractionTrigger nearby(int distance, QString species = {});
InteractionTrigger sameHeight(QString species = {});
InteractionTrigger count(int minimum, QString species = {});
InteractionTrigger all(std::vector<InteractionTrigger> rules);
InteractionTrigger any(std::vector<InteractionTrigger> rules);
InteractionTrigger negate(InteractionTrigger rule);
}

struct DemonInteraction {
    virtual ~DemonInteraction() = default;
    QString id, characterId;
    double cooldownMs = 1000;
    int maxConcurrent = 1, priority = 0;
    bool cancelOnDrag = true;
    InteractionTrigger rearmWhen;
    virtual bool canTrigger(const InteractionContext &, const InteractionDemon &) const = 0;
    virtual void start(const InteractionContext &, const InteractionDemon &) {}
    virtual InteractionPhase update(const InteractionContext &, const InteractionDemon &,
                                    InteractionPhase, double dt) = 0;
    virtual void cancel(const QString &, InteractionCancel) {}
    virtual void end(const QString &) {}
    virtual void reset() {}
};

struct InteractionSprite {
    QString id;
    int first = 0, count = 1, scale = 1;
    double fps = 8., angle = 0., opacity = 1.;
    unsigned tint = 0xffffffff;
    bool loop = false, additive = false, fade = true;
    QString ending;
};
struct InteractionParticle {
    enum class Kind { Pixel, Smoke, Fragment, Spark, Ray, Aura, Trail, Shockwave, Ice, Flame, Web, Bubble, Crate, Alert, SplitCube, Snow, Lightning, SlimePool };
    Kind kind = Kind::Pixel;
    QPointF position, velocity;
    double remaining = 0;
    unsigned color = 0xffffffff;
    int size = 0;
    InteractionSprite sprite;
    double age = 0.;
    quint64 order = 0;
    QImage snapshot;
    QPointF visualOffset;
    bool originalVisual = false;
};

struct InteractionProjectile {
    QString actor, target;
    QPointF position, velocity;
    double remaining = 0;
    int damage = 0, radius = 0;
    unsigned color = 0xfff29b44;
    bool homing = false;
    enum class Element { Neutral, Fire, Water };
    Element element = Element::Neutral;
    bool reflectable = false;
    double gravity = 0.;
    bool hitAlongPath = false;
    bool showAtOrigin = false;
    InteractionSprite sprite;
    double age = 0.;
};

class InteractionManager {
    struct Instance {
        QString actor;
        DemonInteraction *definition;
        InteractionPhase phase;
        double remaining = 0;
    };
    double suspendedFor = 0;
    quint64 particleOrder = 0;
    QPointF particleOriginOffset;
    std::vector<DemonInteraction *> definitions;
    std::vector<Instance> instances;
    std::vector<InteractionEvent> events, nextEvents;
    void finish(Instance &, std::optional<InteractionCancel>);
public:
    InteractionManager();
    std::function<void(const InteractionEvent &)> onInteractionStart, onInteractionEnd, onInteractionCancel;
    std::array<InteractionParticle, 512> particles{};
    std::array<InteractionProjectile, 64> projectiles{};
    bool reflectAt(QPoint position);
    bool launch(InteractionProjectile projectile);
    void add(DemonInteraction &definition);
    void publish(InteractionEvent event);
    bool spawn(InteractionParticle particle);
    bool spawnOriginal(InteractionParticle particle) {
        particle.originalVisual = true;
        return spawn(std::move(particle));
    }
    void suspend(double seconds) { suspendedFor = std::max(suspendedFor, seconds); }
    void cancelAll(InteractionCancel reason);
    void cancelCharacter(const QString &species);
    void tick(InteractionContext context, double dt, bool enabled, bool inBattle, int limit,
              const std::function<bool(const QString &)> &allowed);
    std::size_t activeCount() const;
    bool isActive(const QString &actor) const;
};

namespace DesktopActions {
quintptr foregroundWindow();
bool requestMinimizeActiveWindow(bool allowed);
}
}
