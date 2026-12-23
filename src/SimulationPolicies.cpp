#include "SimulationPolicies.h"
#include <algorithm>
#include <cmath>
#include <limits>
namespace dsp::simulation {
void recover(DemonManager &manager, const DemonCatalog &catalog, double dt,
             const BattleMembership &inBattle, const RecoveryNotification &onRecovery) {
    for (auto &unit : manager.instances) {
        if (unit.recoverOutsideBattle(dt, inBattle(unit.id), *catalog.find(unit.species)))
            onRecovery(unit.id);
    }
}
std::optional<QJsonArray> expireReminders(const QJsonArray &reminders,
    const Clock &now, const ReminderNotification &notify) {
    QJsonArray remaining;
    bool changed = false;
    for (auto v : reminders) {
        auto j = v.toObject();
        if (j["due"].toDouble() <= now()) {
            notify(j["text"].toString());
            changed = true;
        } else
            remaining << v;
    }
    if (changed) return remaining;
    return std::nullopt;
}
double advanceTickTime(qint64 now, qint64 &previous) {
    const double dt = std::clamp((now - previous) / 1000., 0., .2);
    previous = now;
    return dt;
}
bool turnDue(bool active, bool busy, double dt, double &elapsed) {
    if (!active || busy) return false;
    elapsed += dt;
    if (elapsed >= .35) {
        elapsed = 0;
        return true;
    }
    return false;
}
QStringList summonableSpecies(const QStringList &catalogIds,
                              const QStringList &livingSpecies,
                              const QStringList &defeatedSpecies,
                              const QStringList &lockedSpecies) {
    QStringList result;
    for (const auto &id : catalogIds) {
        if (lockedSpecies.contains(id)) continue;
        if (defeatedSpecies.contains(id) && !livingSpecies.contains(id)) continue;
        result.append(id);
    }
    return result;
}
QStringList encounterSpecies(const DemonCatalog &catalog, const QStringList &available,
                             int demiFiendLevel, int campaignStage) {
    const int anchor = std::clamp(demiFiendLevel, 1, 99);
    const int minimum = std::max(1, anchor - 8);
    const int maximum = std::min(99, anchor + 3);
    QStringList candidates;
    int nearest = 100;
    for (const auto &id : available) {
        const auto *species = catalog.find(id);
        if (!species) continue;
        if (campaignStage >= 0 && catalog.encounterStage(id) != campaignStage) continue;
        const int difference = std::abs(species->stats.level - anchor);
        nearest = std::min(nearest, difference);
        if (species->stats.level >= minimum && species->stats.level <= maximum)
            candidates.append(id);
    }
    if (!candidates.isEmpty()) return candidates;
    // A sparse external roster must still produce a reachable fallback.
    for (const auto &id : available) {
        const auto *species = catalog.find(id);
        if (campaignStage >= 0 && catalog.encounterStage(id) != campaignStage) continue;
        if (species && std::abs(species->stats.level - anchor) == nearest)
            candidates.append(id);
    }
    return candidates;
}
int encounterGroupSize(int demiFiendLevel, int capacity, quint32 boundedRoll) {
    if (capacity <= 0) return 0;
    const int level = std::clamp(demiFiendLevel, 1, 99);
    // DSP campaign proxy: raise the maximum opposing group at level bands;
    // structural capacity can always lower it. No party-stat input is used.
    const int levelMaximum = std::clamp(1 + (level - 1) / 25, 1, 4);
    const int maximum = std::min(capacity, levelMaximum);
    return 1 + int(std::min<quint32>(boundedRoll, quint32(maximum - 1)));
}
QStringList encounterParty(const DemonCatalog &catalog, const QStringList &available,
                           int demiFiendLevel, int opponentCount, const BoundedRoll &roll,
                           int campaignStage) {
    if (!roll || opponentCount <= 0) return {};
    const int anchor = std::clamp(demiFiendLevel, 1, 99);
    const auto pool = encounterSpecies(catalog, available, anchor, campaignStage);
    if (pool.isEmpty()) return {};
    QStringList result;
    qint64 totalLevel = 0;
    const qint64 budget = qint64(anchor) * opponentCount;
    for (int slot = 0; slot < opponentCount; ++slot) {
        QStringList eligible;
        for (const auto &id : pool) {
            const auto *species = catalog.find(id);
            if (species && totalLevel + species->stats.level <= budget)
                eligible.append(id);
        }
        if (eligible.isEmpty()) {
            if (result.isEmpty()) {
                auto nearest = pool.first();
                int nearestDifference = std::numeric_limits<int>::max();
                for (const auto &id : pool) {
                    const auto *species = catalog.find(id);
                    if (!species) continue;
                    const int difference = std::abs(species->stats.level - anchor);
                    if (difference < nearestDifference) {
                        nearest = id;
                        nearestDifference = difference;
                    }
                }
                result.append(nearest);
            }
            break;
        }
        const auto index = std::min<quint32>(roll(quint32(eligible.size())),
                                             quint32(eligible.size() - 1));
        const auto id = eligible.at(int(index));
        result.append(id);
        totalLevel += catalog.find(id)->stats.level;
    }
    return result;
}
int campaignStageAfterBoss(int currentStage, const QString &bossId) {
    static const QMap<QString, int> milestones{
        {"Forneus", 1}, {"Matador", 2}, {"Thor", 3}, {"Mizuchi", 4},
        {"Sakahagi", 5}, {"Surt", 6}, {"Mada", 7}
    };
    const int current = std::clamp(currentStage, 0, 7);
    return std::max(current, milestones.value(bossId, current));
}
int battleExperienceReward(int defeatedLevelTotal, int defeatedCount,
                           int demiFiendLevel, bool bossEncounter) {
    const qint64 total = std::max(0, defeatedLevelTotal);
    const qint64 average = defeatedCount > 0
        ? std::max<qint64>(1, total / defeatedCount) : 1;
    const qint64 base = defeatedCount > 0
        ? std::max<qint64>(1, total * 100 / defeatedCount) : 100;
    const qint64 difference = defeatedCount > 0 && demiFiendLevel > 0
        ? qint64(demiFiendLevel) - average : 0;
    // ENC documents 10/13 when DF is >5 levels above the enemy and 5/9
    // when >11 levels above. For a mixed group, its integer average is a DSP
    // approximation. Enemy levels above DF keep the unscaled DSP baseline.
    const qint64 numerator = difference >= 12 ? 5 : difference >= 6 ? 10 : 13;
    const qint64 denominator = difference >= 12 ? 9 : difference >= 6 ? 13 : 13;
    const qint64 adjusted = difference >= 6
        ? std::max<qint64>(1, base * numerator / denominator) : base;
    Q_UNUSED(bossEncounter);
    return int(std::min<qint64>(adjusted, std::numeric_limits<int>::max()));
}
int experienceRequiredForNextLevel(int currentLevel, int defaultLevel,
                                   bool demiFiend) {
    const qint64 level = std::clamp(currentLevel, 1, 99);
    const qint64 base = std::max<qint64>(100, level * 100);
    if (demiFiend)
        return int(base);
    const qint64 baseLevel = std::clamp(defaultLevel, 1, 99);
    const qint64 numerator = 160 - baseLevel;
    // The source calls the multiplier rough. Ceiling is the explicit DSP
    // rounding choice so a demon never levels below its stated ratio.
    const qint64 scaled = (base * numerator + 59) / 60;
    return int(std::clamp<qint64>(scaled, 1, std::numeric_limits<int>::max()));
}
int watchfulReserveExperience(int activeReward) {
    return std::max(0, activeReward) / 2;
}
int hitChance(int baseAccuracy, int attackerSpeed, int defenderSpeed,
              int accuracyStageAdvantage, bool blind, bool fear,
              bool unstableTerrain, bool ambushed) {
    const qint64 raw = qint64(baseAccuracy) + 2LL * (qint64(attackerSpeed) - defenderSpeed) +
        7LL * accuracyStageAdvantage - (blind ? 30 : 0) - (fear ? 15 : 0) -
        (unstableTerrain ? 12 : 0) - (ambushed ? 18 : 0);
    return int(std::clamp<qint64>(raw, 25, 99));
}
int hpSkillCost(int maximumHp, double percent) {
    if (maximumHp <= 0 || !std::isfinite(percent) || percent <= 0.) return 0;
    const double cost = std::ceil(double(maximumHp) * percent / 100.);
    return int(std::clamp(cost, 0., double(std::numeric_limits<int>::max())));
}
int healingAmount(int maximumHp, int casterMagic, double rate) {
    if (maximumHp <= 0 || !std::isfinite(rate) || rate <= 0.) return 0;
    if (rate >= 1.) return maximumHp;
    const double amount = std::round(double(maximumHp) * rate + 2. * casterMagic);
    return int(std::clamp(amount, 0., double(maximumHp)));
}
int hitCount(int minimum, int maximum, quint32 boundedRoll) {
    minimum = std::max(1, minimum);
    maximum = std::max(minimum, maximum);
    const quint64 span = quint64(maximum) - quint64(minimum) + 1;
    return minimum + int(quint64(boundedRoll) % span);
}
double randomPowerMultiplier(int maximum, quint32 boundedRoll) {
    maximum = std::max(1, maximum);
    return maximum > 1 ? 1. + double(boundedRoll % quint32(maximum)) : 1.;
}
int criticalChance(int base, bool baseSpecified, int luck, int skillBonus) {
    const qint64 chance = baseSpecified ? qint64(base) :
        qint64(5) + qint64(luck) / 3 + skillBonus;
    return int(std::clamp<qint64>(chance, 0, 100));
}
int damageAmount(double power, double protection, double strength, double affinity,
                 double focus, double secondary, double randomPower, double airborne,
                 double curse, double critical, bool physicalBerserk,
                 bool defenderBerserk, double defenseStage) {
    double amount = std::max(1., 4. * power - protection) * strength * affinity * focus *
        secondary * randomPower * airborne * curse * critical *
        (physicalBerserk ? 1.3 : 1.) / (defenderBerserk ? 1.3 : 1.) /
        std::max(0.01, defenseStage);
    if (!std::isfinite(amount)) return amount > 0. ? std::numeric_limits<int>::max() : 1;
    amount = std::round(std::max(1., amount));
    return int(std::min(amount, double(std::numeric_limits<int>::max())));
}
double affinityDamageMultiplier(const QString &rule, bool ignoreResistance) {
    if (rule == "weak") return 1.5;
    if (rule == "resist" && !ignoreResistance) return .5;
    if (rule == "null") return 0.;
    // Repel and drain are resolved before damage; their direct multiplier is neutral.
    return 1.;
}
QString resolveAffinityRule(QString innateRule, bool barrier, bool ward,
                            bool physicalPierce, bool physicalCategory) {
    QString resolved = barrier ? QStringLiteral("repel") : std::move(innateRule);
    if (ward) resolved = QStringLiteral("null");
    if (physicalPierce && physicalCategory &&
        (resolved == "resist" || resolved == "null" || resolved == "drain"))
        resolved = QStringLiteral("normal");
    return resolved;
}
PressOutcome combinePressOutcomes(PressOutcome current, PressOutcome next) {
    return std::max(current, next);
}
int stageAfterDelta(int current, int delta) {
    return int(std::clamp<qint64>(qint64(current) + delta, -4, 4));
}
double stageMultiplier(int stage) {
    return 1. + .15 * std::clamp(stage, -4, 4);
}
int conditionDuration(const QString &condition, quint32 boundedRoll) {
    if (condition == "poison" || condition == "sleep")
        return 3 + int(std::min<quint32>(boundedRoll, 6));
    if (condition == "absence") return 2;
    if (condition == "curse" || condition == "berserk") return 3;
    if (condition == "panic" || condition == "charm") return 2;
    if (condition == "stone") return -1;
    if (condition.isEmpty()) return 0;
    return 1;
}
}
