#pragma once
#include "Core.h"

namespace dsp::simulation {
// Ports expose only the information and notifications needed by each policy.
using BattleMembership = std::function<bool(const QString &)>;
using RecoveryNotification = std::function<void(const QString &)>;
void recover(DemonManager &manager, const DemonCatalog &catalog, double dt,
             const BattleMembership &inBattle, const RecoveryNotification &onRecovery);
using Clock = std::function<qint64()>;
using ReminderNotification = std::function<void(const QString &)>;
std::optional<QJsonArray> expireReminders(const QJsonArray &reminders,
    const Clock &now, const ReminderNotification &notify);
// Advance the simulation clock once per tick. Delays above 200 ms are
// deliberately discarded, as in the original Service::tick.
double advanceTickTime(qint64 now, qint64 &previous);
bool turnDue(bool active, bool busy, double dt, double &elapsed);
// A species with defeated-only instances is unavailable for another summon
// until one of those instances is revived. Boss locks remain authoritative.
QStringList summonableSpecies(const QStringList &catalogIds,
                              const QStringList &livingSpecies,
                              const QStringList &defeatedSpecies,
                              const QStringList &lockedSpecies);
// Candidate band for random encounters, anchored only to the Demi-Fiend level.
// Keeps nearby lower threats and allows a small upper-level challenge.
QStringList encounterSpecies(const DemonCatalog &catalog, const QStringList &available,
                             int demiFiendLevel, int campaignStage = -1);
// DSP encounter quantity is anchored only to protagonist level and capacity.
int encounterGroupMaximum(int unlockedDemonSpecies, int capacity);
int encounterGroupSize(int unlockedDemonSpecies, int capacity, quint32 boundedRoll);
using BoundedRoll = std::function<quint32(quint32)>;
// Select opponents with a collective level budget anchored to Demi-Fiend.
QStringList encounterParty(const DemonCatalog &catalog, const QStringList &available,
                           int demiFiendLevel, int opponentCount, const BoundedRoll &roll,
                           int campaignStage = -1);
// Original Nocturne milestones advance the DSP's linear encounter chapter.
// Unknown and crossover-only bosses leave the chapter unchanged.
int campaignStageAfterBoss(int currentStage, const QString &bossId);
// Uses the two documented Nocturne level-difference thresholds over the DSP
// defeated-level baseline. Group average and integer rounding are DSP rules.
int battleExperienceReward(int defeatedLevelTotal, int defeatedCount,
                           int demiFiendLevel, bool bossEncounter);
// Guide approximation for the per-level demon XP curve. Demi-Fiend uses the
// DSP baseline; demon default level scales the requirement by (160-Lv)/60.
int experienceRequiredForNextLevel(int currentLevel, int defaultLevel,
                                   bool demiFiend);
int watchfulReserveExperience(int activeReward);
// Existing DSP hit formula isolated from battle presentation for table tests.
int hitChance(int baseAccuracy, int attackerSpeed, int defenderSpeed,
              int accuracyStageAdvantage, bool blind, bool fear,
              bool unstableTerrain, bool ambushed);
int hitChanceWithStages(int baseAccuracy, int attackerSpeed, int defenderSpeed,
                        int attackerBuff, int attackerDebuff,
                        int defenderBuff, int defenderDebuff,
                        bool blind, bool fear, bool unstableTerrain, bool ambushed);
int hpSkillCost(int maximumHp, double percent);
int healingAmount(int maximumHp, int casterMagic, double rate);
int hitCount(int minimum, int maximum, quint32 boundedRoll);
double randomPowerMultiplier(int maximum, quint32 boundedRoll);
int criticalChance(int base, bool baseSpecified, int luck, int skillBonus);
int lightningShockChance(int baseChance, bool weakToLightning, const QString &ailmentRule,
                         int attackerLuck, int defenderLuck);
bool guaranteedPhysicalCritical(bool physicalAttack, bool frozen, bool lightningShock);
int mightCriticalBonus(bool basicPhysicalAttack, bool hasMight);
double passiveElementBoostMultiplier(const QString &passive, const QString &element, bool unlocked);
double passivePhysicalMultiplier(bool physicalAttack, bool unlocked);
int passiveMaximum(int base, bool bonus, bool gain, bool surge);
bool shouldEndure(int hp, int damage, bool unlocked, bool used);
QString basicAttackTargetScope(bool attackAllUnlocked);
int postBattleAidAmount(int maximum);
int passiveDrainAttackAmount(int damage, bool unlocked);
int currentHpPercentageDamage(int currentHp, int percent);
int damageToLeaveHp(int currentHp, int remainingHp);
int levelScaledDeathChance(int baseChance, double chancePerLevel, int level);
int lowestHpRatioIndex(const QVector<QPair<int, int>> &hpAndMaximum);
int counterattackChance();
double counterattackMultiplier(bool counter, bool retaliate, bool avenge);
int damageAmount(double power, double protection, double strength, double affinity,
                 double focus, double secondary, double randomPower, double airborne,
                 double curse, double critical, bool physicalBerserk,
                 bool defenderBerserk, double defenseStage);
double affinityDamageMultiplier(const QString &rule, bool ignoreResistance);
QString affinityWithPassives(const QString &innateRule, const QString &element,
                             const QStringList &unlockedPassives);
QString resolveAffinityRule(QString innateRule, bool barrier, bool ward,
                            bool physicalPierce, bool physicalCategory);
PressOutcome combinePressOutcomes(PressOutcome current, PressOutcome next);
int stageAfterDelta(int current, int delta);
double stageMultiplier(int stage);
double combinedStageMultiplier(int positiveStages, int negativeStages);
// DSP condition turn counts. The bounded roll is expected in [0, 6] for
// variable poison/sleep duration and is clamped for deterministic callers.
int conditionDuration(const QString &condition, quint32 boundedRoll = 0);
}
