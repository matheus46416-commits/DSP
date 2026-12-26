#include <QPointer>
#pragma once
#include "PerformanceProbe.h"
#include "Core.h"
#include "ArenaCatalog.h"
#include "ItemCatalog.h"
#include "InteractionManager.h"
#include "CreeperInteraction.h"
#include "OverlayWidget.h"
#include "SharedDesktopSurface.h"
#include <QElapsedTimer>
#include <QLocalServer>
#include <QLockFile>
#include <QObject>
#include <QSystemTrayIcon>
#include <memory>
class QDialog;
class QLabel;
class QListWidget;
class QPushButton;
namespace dsp {
struct CommandResult {
    bool ok;
    QString text;
};
class DesktopArena;
class HerobrineBattleAudio;
class Service : public QObject {
    DemonCatalog catalog;
    ArenaCatalog arenaCatalog;
    ItemCatalog itemCatalog;
    PendingItems pendingItems;
    QMap<QString,QPair<double,qint64>> itemScales;
    bool itemEncounterRequested=false;
    struct DesktopItem {
        ItemDefinition definition;
        ItemFall fall;
        QRect area;
        std::unique_ptr<QWidget> window;
        OverlayWidget *model=nullptr;
    };
    std::vector<std::unique_ptr<DesktopItem>> fallingItems;
    double itemCountdown=300.;
    bool dropItem(const QString &id,std::optional<int> x={});
    void tickItems(double dt);
    void applyItem(const QString &id,const PendingItem &item);
    void applyOpeningItems(const QStringList &participants);
    ConfigurationManager config;
    DemonManager manager;
    TeamBattleController battle;
    // Player-owned demons dismissed from the active desktop roster retain
    // their session progress here. They are checkpointed separately and do
    // not consume an active summon slot.
    QMap<QString, DemonInstance> exorcisedPlayerInstances;
    QLocalServer server;
    QLockFile lock;
    QMap<QString, OverlayWidget *> windows;
    QList<QPointer<OverlayWidget>> retiredOverlays;
    void retireOverlay(OverlayWidget *window);
    std::unique_ptr<SharedDesktopSurface> sharedSurface;
    PerformanceProbe performanceProbe;
    QElapsedTimer clock;
    qint64 previous = 0;
    double battleElapsed = 0;
    RandomEncounterSchedule randomSchedule;
    qint64 nextHerobrineCheck = 60000;
    void tickHerobrine(qint64 now);
    std::array<std::unique_ptr<QWidget>, 2> turnHud;
    std::unique_ptr<DesktopArena> desktopArena;
    QString encounterBossId, encounterBossSpecies;
    QStringList encounterFirst, encounterSecond, encounterBossTeam;
    QHash<QString, QString> encounterSpeciesById;
    quint64 facingEncounter = 0;
    bool facingDragChanged = false;
    QMap<QString, bool> encounterFacing;
    static constexpr int BossThreshold = 10;
    static const QList<QStringList> bossEncounters;
    static const QStringList bossSpecies;
    QStringList nextBossTeam() const;
    QStringList temporaryBossIds() const;
    void recordBossWin(const QString &id);
    void recordCommonEnemyDefeats(const QStringList &enemyIds, bool playerVictory);
    QStringList availableSpecies() const;
    int unlockedDemonSpeciesCount() const;
    QStringList unlockedArenaBosses() const;
    void finishBossProgress();
    void cleanupEncounterOpponents();
    int protagonistLevel() const;
    QString protagonistInstanceId() const;
    bool initializeCampaign(QString *error = nullptr);
    bool ensureStarterPixie(QString *error = nullptr);
    bool captureCampaignCheckpoint(const QString &boss, QString *error = nullptr);
    bool restoreCampaignCheckpoint(QString *error = nullptr);
    bool protagonistWasDefeated() const;
    // A single encounter lifecycle is used by natural and test encounters.
    std::unique_ptr<HerobrineBattleAudio> herobrineAudio;
    QStringList herobrineIntroParty;
    QElapsedTimer herobrineIntroClock;
    bool herobrineIntroMinimize=false;
    bool herobrineIntroRevealing=false;
    bool beginHerobrineIntro(const QStringList &party, bool silent,
                             bool minimize, QString *error=nullptr);
    QSet<quintptr> herobrineProtectedWindows() const;
    bool advanceHerobrineIntro();
    void stopHerobrineAudio();
    void cancelHerobrineIntro();
    std::optional<QRect> spawnZone;
    QSystemTrayIcon *tray = nullptr;
    std::unique_ptr<QDialog> panel;
    QListWidget *activeDemons = nullptr;
    QLabel *panelStatus = nullptr;
    QPushButton *manualButton = nullptr;
    QStringList activeRows;
    QString lastBattleReport;
    QMap<QString, QString> battleNames;
    bool paused = false, demonsHidden = false;
    qint64 pausedAt = 0, pausedDuration = 0;
    qint64 simulationTime() const { return (paused ? pausedAt : clock.elapsed()) - pausedDuration; }
    void showPanel();
    void openDemonStatus(const DemonSpecies &species, const DemonInstance *unit = nullptr);
    void refreshPanel();
    void setPaused(bool enabled);
    void setDemonsHidden(bool enabled);
    QString battleReportText() const;
    QString mode = "normal", selected;
    QString startupError;
    bool ready = false, dirty = false;
    void configureShortcuts(OverlayWidget *window);
    void tick();
    static void logEvent(const QString &message);
    void advanceInstances(double dt);
    void advanceBattle();
    void advanceInteractionDamage(qint64 now);
    void applyInteractionDamage(const QString &id, int amount, bool area, qint64 now);
    struct PendingInteractionDamage { int amount = 0; bool area = false; };
    QMap<QString, PendingInteractionDamage> pendingInteractionDamage;
    void updateBattlePresentation(qint64 now);
    void recoverInstances(double dt);
    void scheduleBattleTurn(double dt);
    void processReminders();
    void tickDesktopInteractions(qint64 now, double dt);

    void randomEncounter(qint64 now);
    QString summonAtDefaultPosition(const QString &species, QString *error = nullptr,
                                    bool encounterOpponent = false);
    QMap<QString, int> assignedTeams;
    CommandResult handleTeamMenu(const QString &id, const QString &action);
    bool startBattle(const QStringList &first, const QStringList &second, QString *error = nullptr, bool herobrine = false);
    QMap<QString,qint64> levelEffectStarts;
    std::unique_ptr<QWidget> drawOverlay;
    qint64 drawStarted = 0;
    void tickWander(double dt);
    struct CrashMotion {
        QPointF position, velocity;
        QPoint lastDrag;
        qint64 lastDragTime = 0;
        std::optional<int> destination;
        bool flying = false, run = false, sleeping = false, arrived = false;
    };
    QMap<QString, CrashMotion> crashMotion;
    bool tickCrash(DemonInstance &unit, OverlayWidget *window, const QRect &bounds, double dt);
    void crashAction(const QString &id, const QString &action);

    bool wanderBlocked() const;
    bool interactionPresentationActive() const;
    QMap<QString, qint64> reportUntil;
    void chooseManualMove(const QString &id);
    CreeperInteraction creeperInteraction;
    InteractionManager interactions;
    std::unique_ptr<QWidget> interactionOverlay, projectileInput;
    std::vector<std::unique_ptr<DemonInteraction>> customInteractions;
    std::vector<InteractionDemon> interactionDemons;
    std::vector<QRect> interactionMonitors, interactionWorkAreas;
    QStringList reactionsAwaitingRemoval;
    struct InteractionStatus {
        InteractionEffect type;
        qint64 expires;
        QString variant;
    };
    QMultiMap<QString, InteractionStatus> interactionStatuses;
    QMap<QString, qint64> infectionImmunity;
    struct FallenDemon {
        QString species;
        QPoint position;
        qint64 expires = 0;
        QPoint center;
        DemonInstance snapshot;
    };
    QMap<QString, FallenDemon> interactionFallen;
    std::vector<InteractionFallen> fallenView;
    QPoint interactionCursor;
    double interactionIdle = 0;
    friend struct EffectDispatcherTestAccess;
    friend struct ModuleBoundaryTestAccess;
    friend struct SimulationCoordinationTestAccess;
    friend struct HerobrineScenarioTestAccess;
    friend struct ItemVisionTestAccess;
    void dispatchInteractionEffect(const EffectRequest &, const InteractionContext &, qint64,
                                   const std::function<void(const QString &)> &);
    void configureInteractions();
    void syncBattleEffects(qint64 now);
    void syncWindows();
    void refreshSharedPresentation();
    void arrangeTeams(const QStringList &first, const QStringList &second);
    void syncTurnHud();
    bool save(QString *error = nullptr);
    bool restoreSnapshots(QString *error);
    CommandResult searchInBrowser(const QString &question);

  public:
    explicit Service(QObject *parent = nullptr);
    ~Service() override;
    bool start(QString *error = nullptr);
    CommandResult execute(const QStringList &args);
    static QString endpoint();
    static QString dataPath();
};
} // namespace dsp
