#pragma once
#include <algorithm>
#include <QJsonArray>
#include <QJsonObject>
#include <QMap>
#include <QPointF>
#include <QRect>
#include <QRandomGenerator>
#include <QSet>
#include <QStringList>
#include <QVector>
#include <array>
#include <functional>
#include <optional>
namespace dsp::simulation { int stageAfterDelta(int current, int delta); }
namespace dsp {
struct Stats {
    int hp = 100, mp = 30, attack = 18, defense = 10, speed = 12, level = 1;
    int magic = 0, luck = 0;
};
struct DemonSpecies {
    QString id, name, description, model, lore, portrait;
    QJsonObject spriteActions, moveAnimations, externalInteraction, visual, animationClips, skillAnimations;
    QStringList animations, skills;
    QMap<QString, double> affinities, clipDurations;
    Stats stats;
    float pitch = 0, yaw = 0;
    QString race, clipPath, alignment, progressionModel;
    QString sex = QStringLiteral("object");
    float renderSize = 0, viewportScale = 1, size = 1;
    int targetHeightPx = 0; // zero: legacy sizing for unconverted definitions
    QJsonObject skillDetails;
    QMap<QString, int> unlockLevels;
    QMap<int, QJsonObject> gearProgression;
    bool progressionCatalog = false;
    bool combatEligible = true;
    bool skillUnlocked(const QString &name, int level) const;
    QStringList unlockedSkills(int level) const;
    int gainLimit() const;
    QJsonObject gearVisual(int level) const;
    QJsonObject elementalRules;
    QJsonObject interaction;
    bool airborne = false;
    bool isStatic() const { return animations.size() == 1 && animations.first() == "idle"; }
    QJsonObject json() const;
};
class DemonCatalog {
    QMap<QString, DemonSpecies> entries;
    QMap<QString, int> encounterStages;

  public:
    bool load(const QString &file, QString *error = nullptr);
    const DemonSpecies *find(const QString &id) const;
    QJsonArray json() const;
    int encounterStage(const QString &id) const { return encounterStages.value(id, -1); }
    QStringList ids() const {
        QStringList result;
        for (auto it = entries.cbegin(); it != entries.cend(); ++it)
            if (it->combatEligible) result.append(it.key());
        return result;
    }
};
class AnimationController {
    QString state_ = "idle";
    double time_ = 0, duration_ = 2, speed_ = 1;
    bool loop_ = true;
    quint64 revision_ = 0;

  public:
    bool play(const QString &name, const QStringList &available, bool interrupt = true,
              double speed = 1, bool loop = false, double clipDuration = 0);
    void advance(double dt);
    QString state() const {
        return state_;
    }
    quint64 revision() const { return revision_; }
    double time() const {
        return time_;
    }
    double progress() const {
        return time_ / duration_;
    }
    bool finished() const {
        return !loop_ && time_ >= duration_;
    }
};
struct WanderState {
    enum Phase { Resting, Walking, Falling, Paused };
    Phase phase = Resting;
    double remaining = 2, cooldown = 0, fallSpeed = 0;
    QPointF position, destination, velocity;
    bool initialized = false;
    static double speedFor(int agility);
    void advance(QPoint &current, const QRect &bounds, bool airborne, bool enabled,
                 bool blocked, double speed, double dt, QRandomGenerator &rng,
                 const std::function<bool(QPoint)> &occupied = {});
};
struct BattleReport {
    int damage = 0, received = 0, healing = 0, revives = 0, gained = 0, spent = 0;
};
struct DemonInstance {
    QString tactic = "free";
    bool wander = true;
    bool manuallyPlaced = false;
    WanderState pet;
    double recoveryElapsed = 0.;
    bool recoverOutsideBattle(double dt, bool inBattle, const DemonSpecies &definition);
    QString wanderClip;
    QString id, species;
    QPoint position;
    Stats stats;
    // Distinguishes the player's owned roster from persistent enemy instances.
    // Older saves have no ownership bit and retain the legacy player default.
    bool playerOwned = true;
    AnimationController animation;
    bool removing = false, automatic = false;
    bool exorciseAfterHurt = false;
    bool revivalPending = false;
    double age = 0, nextAction = 10;
    int levelsGained = 0;
    // Unspent experience toward the next level. Legacy saves default to zero.
    int experience = 0;
    bool chargedCreeper = false;
    // Temporary encounter maxima are intentionally excluded from saves.
    std::optional<QPair<int, int>> encounterVitals;
    void setEncounterVitals(int hp, int mp);
    bool chargeFromLightning(const DemonSpecies &definition);
    Stats effectiveStats(const DemonSpecies &definition) const;
    void recalculate(const DemonSpecies &definition);
    bool gainLevel(const DemonSpecies &definition);
    int experienceForNextLevel(const DemonSpecies &definition) const;
    int gainExperience(const DemonSpecies &definition, int amount);
    int maxMp(const DemonSpecies &definition) const;
    int maxHp(const DemonSpecies &definition) const;
    QJsonObject json() const;
};
class ConfigurationManager {
    QString file_;

  public:
    QJsonObject values;
    explicit ConfigurationManager(QString file);
    bool load(QString *error = nullptr);
    bool save(QString *error = nullptr) const;
    bool set(const QString &key, const QJsonValue &value, QString *error = nullptr);
};
class DemonManager {
    DemonCatalog &catalog;

  public:
    QMap<QString, DemonInstance> instances;
    static constexpr int MaxActive = 8;
    int limit = MaxActive;
    int effectiveLimit() const { return std::clamp(limit, 1, MaxActive); }
    std::function<std::optional<QPoint>(const DemonSpecies &, QPoint)> findSpawnPosition;
    explicit DemonManager(DemonCatalog &c) : catalog(c) {}
    QString summon(const QString &species, QPoint position, QString *error = nullptr);
    bool revive(const QString &id, double hpRate = 1.0, QString *error = nullptr);
    bool play(const QString &id, const QString &animation, QString *error = nullptr);
    bool playDamage(const QString &id, const QString &animation = QStringLiteral("hurt"));
    void advance(double dt);
    QJsonArray json(bool includeDefeated = true) const;
    bool restore(const QJsonArray &data, QString *error = nullptr);
};
class RandomEncounterSchedule {
    qint64 due = 2 * 60 * 1000LL;
  public:
    void start(qint64 now);
    bool takeDue(qint64 now, QRandomGenerator &random, bool blocked = false);
    qint64 nextAt() const { return due; }
};

enum class PressOutcome { Normal, Pass, Bonus, Penalty, EndPhase };
struct PressTurnSystem {
    int full = 0, half = 0;
    bool empty() const { return full + half == 0; }
    void begin(int members) { full = members; half = 0; }
    void consume(PressOutcome outcome);
};
struct CombatChoice {
    QString skill, target;
};
struct CombatImpact {
    QString target, animation, visual;
    int damage = 0;
    bool missed = false;
    QString indicator;
    QString skill;
};
struct BattleEvent {
    QString actor, target, message, skill;
};
// Select one valid AI candidate from relative integer weights. A supplied roll
// keeps policy tests reproducible and preserves duplicate candidate entries.
int weightedChoiceIndex(const QVector<int> &weights, quint32 roll);
class TeamBattleController;
class CombatAI {
  public:
    CombatChoice choose(const TeamBattleController &battle, const QString &actor) const;
};

class TeamBattleController {
    friend class CombatAI;
    struct Condition { QString name; int turns = 0; QString source; bool lightningShock = false; };
    struct Team {
        QStringList members;
        QMap<QString, DemonInstance> fallen;
        QMap<QString, int> positiveStages, negativeStages;
        QMap<QString, int> stages;
        QMap<QString, QMap<QString, QString>> known;
        int cursor = 0, unstableTerrainTurns = 0;
        QSet<QString> physicalBarrier, magicBarrier;
    };
    DemonManager &manager;
    DemonCatalog &catalog;
    std::array<Team, 2> teams;
    PressTurnSystem icons;
    CombatAI ai;
    int side = 0, phase_ = 0, turn_ = 0;
    bool active_ = false;
    quint64 encounterSerial_ = 0;
    bool bossEncounter_ = false;
    QSet<QString> defeated_;
    QSet<QString> endureUsed_;
    QString actor, target, playing;
    QStringList celebrating;
    QSet<QString> levelUps, postBattle, drawDefeats;
    QMap<QString,QPoint> lastPositions;
    std::optional<QPoint> drawPosition;
    QString result_;
    std::optional<CombatChoice> pending;
    std::optional<double> pendingEffectTime;
    QString timedAttacker;
    quint64 timedRevision = 0;
    QList<CombatImpact> feedback;
    // The combat calculation runs once (including multi-hit and reflection);
    // actual damage stats are committed only when their presentation is ready.
    struct DamageStats { Stats stats; int levelsGained; };
    QMap<QString, DamageStats> deferredDamage;
    bool waitingEffects = false;
    void applyDeferredDamage(const QString &id);
    void traceBattle(const QString &event) const;
    QMap<QString, Condition> conditions;
    QSet<QString> focused, magicFocused, lightWard;
    QMap<QString, CombatChoice> charging;
    QMap<QString, QJsonObject> copiedSkills;
    QMap<QString, QMap<QString, QJsonObject>> bossSkills;
    QMap<QString, QString> mirrorOwners;
    QSet<QString> fixedBossKits;
    QMap<QString, int> physicalResistance, temporaryMagicBarrier, affinityShiftDuration,
        personalEvasion, personalDefense, extraTurnPhase, flyFormTurns;
    QMap<QString, int> bossPhases;
    bool noahElementRestriction = false;
    int noahElementCycle = 0;
    bool kagutsuchiCycle = false;
    int kagutsuchiTick = 0;
    bool repeatActor = false;
    bool snowWard[2] = {};
    QJsonObject skillFor(const QString &id, const QString &name) const;
    QStringList battleSkillNames(const QString &id) const;
    std::function<quint32(quint32)> random;

    bool canTargetStatus(const QString &id, const QJsonObject &skill) const;
    bool canTakeFlyForm(const QString &id) const;
    int teamOf(const QString &id) const;
    bool animating(const QString &id) const;
    QStringList living(int team, bool includeMirrors = true) const;
    void discardMirrors();
    const DemonSpecies &species(const QString &id) const;
    int hpCost(const QString &id, const QJsonObject &skill) const;
    QString affinity(const QString &id, const QString &element) const;
    void resolve(CombatChoice choice, bool deferDamage);
    void prepareNext();
    void finish();
  public:
    TeamBattleController(DemonManager &m, DemonCatalog &c, std::function<quint32(quint32)> rng = {});
    bool setRandom(std::function<quint32(quint32)> rng) {
        if (active_ || busy() || !rng) return false;
        random = std::move(rng);
        return true;
    }
    bool start(QStringList a, QStringList b, QString *error = nullptr, bool protectFromIce = false,
               bool bossEncounter = false, int bossAppearance = 0);
    BattleEvent step(std::optional<CombatChoice> manual = {});
    bool awaitingManual() const;
    QMap<QString, QStringList> manualMoves() const;
    bool hasSnowWard(int team) const { return active_ && team >= 0 && team < 2 && snowWard[team]; }
    bool participated(const QString &id) const { return teamOf(id) >= 0; }
    // Opening item conditions deliberately bypass affinity rolls: the item
    // defines the initial state of the encounter, not a castable skill.
    QStringList applyItemCondition(const QString &collector,const QString &condition,const QString &scope,int turns) {
        const int team=active_?teamOf(collector):-1;
        if(team<0 || turns<1 || turns>10 ||
           !QStringList{"charm","sleep","poison","shock","freeze","panic","mute","fear","burn","curse","berserk","bind","stun"}.contains(condition)) return {};
        QStringList targets;
        if(scope=="self") targets={collector};
        else if(scope=="allies") targets=living(team);
        else if(scope=="enemies") targets=living(1-team);
        else if(scope=="everyone") targets=living(team)+living(1-team);
        QStringList applied;
        for(const auto &id:targets) {
            const auto unit=manager.instances.constFind(id);
            if(unit==manager.instances.cend()||unit->removing||unit->stats.hp<=0) continue;
            const QString source=teamOf(id)==team?QString():collector;
            // Repeated pickup refreshes the condition. Different conditions
            // follow the existing engine's single-condition, last-wins rule.
            conditions[id]={condition,turns,source};
            applied.append(id);
        }
        return applied;
    }
    /* DSP_ITEMS_UPDATE_V1 */
    bool applyItemStage(const QString &id,const QString &stat,int delta,bool personal=false) {
        const int team=active_?teamOf(id):-1;
        if(team<0) return false;
        if(stat=="evasion") personalEvasion[id]=simulation::stageAfterDelta(personalEvasion.value(id),delta);
        else if(stat=="defense" && personal)
            personalDefense[id]=simulation::stageAfterDelta(personalDefense.value(id),delta);
        else {
            auto &target = teams[team];
            if (delta > 0)
                target.positiveStages[stat] = simulation::stageAfterDelta(target.positiveStages.value(stat), delta);
            else
                target.negativeStages[stat] = simulation::stageAfterDelta(
                    target.negativeStages.value(stat), int(std::min<qint64>(4, -qint64(delta))));
            target.stages[stat] = target.positiveStages.value(stat) - target.negativeStages.value(stat);
        }
        return true;
    }
    QMap<QString, BattleReport> reports;
    // No callbacks: logic-only simulations have no visual effect to await.
    std::optional<CombatImpact> advance(
        const std::function<void(const CombatImpact &)> &startEffect = {},
        const std::function<bool(const QString &)> &effectPlaying = {});
    bool busy() const;
    const QSet<QString> &levelUpPending() const { return levelUps; }
    const QSet<QString> &postBattlePending() const { return postBattle; }
    QMap<QString, QStringList> learnedSkills;
    void completeLevelUp(const QString &id) { levelUps.remove(id); postBattle.remove(id); learnedSkills.remove(id); }
    bool victoryFinished(const QString &id) const { return !animating(id); }
    std::optional<QPoint> drawReady() const {
        return drawDefeats.isEmpty() ? drawPosition : std::nullopt;
    }
    bool drawPresentationPending() const { return drawPosition.has_value(); }
    void completeDraw() { drawPosition.reset(); }
    bool active() const { return active_; }
    quint64 encounterSerial() const { return encounterSerial_; }
    int encounterTeam(const QString &id) const { return teamOf(id) + 1; }
    bool wasDefeated(const QString &id) const { return defeated_.contains(id); }
    QString currentActor() const { return actor; }
    QString opponent(const QString &id) const;
    QString status(const QString &id) const { return active_ ? conditions.value(id).name : QString(); }
    QString battleForm(const QString &id) const {
        const auto unit = manager.instances.constFind(id);
        return active_ && flyFormTurns.contains(id) && unit != manager.instances.cend() && unit->stats.hp > 0
            ? QStringLiteral("ProtagonistMosca") : QString{};
    }
    std::array<int, 3> combatModifiers(const QString &id) const {
        const int team = active_ ? teamOf(id) : -1;
        if (team < 0)
            return {};
        const auto &stages = teams[team].stages;
        return {stages.value("attack"), stages.value("accuracy") + personalEvasion.value(id),
                stages.value("defense")};
    }
    int displayTeam(const QString &id) const { return active_ ? teamOf(id) + 1 : 0; }
    bool isFirst(const QString &id) const { return teamOf(id) == 0; }
    int activeTeam() const { return side; }
    int kagutsuchiPhase() const { return active_ && kagutsuchiCycle ? std::min(kagutsuchiTick, 16 - kagutsuchiTick) : -1; }
    int fullIcons() const { return icons.full; }
    int halfIcons() const { return icons.half; }
    int turn() const { return turn_; }
    QString result() const { return result_; }
    void cancel();
};
QStringList tokenize(const QString &line, QString *error = nullptr);
} // namespace dsp
