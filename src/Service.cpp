#include "Service.h"
#include "SimulationPolicies.h"
#include "WanderPolicy.h"
#include "NocturneInteractions.h"
#include "BossAudio.h"
#include "HerobrineDesktop.h"
#include <QProcess>
#include <QProcessEnvironment>
#include <QTextBrowser>
#include "interactions/MasterHand.h"
#include "interactions/IronGolem.h"
#include "interactions/Alice.h"
#include "interactions/Ghast.h"
#include "interactions/Frost.h"
#include "interactions/Bowser.h"
#include "interactions/Rescue.h"
#include "interactions/Slime.h"
#include "interactions/Cacodemon.h"
#include <QCache>
#include <QRadialGradient>
#include <QMouseEvent>
#include "interactions/Infection.h"
#include "interactions/Enderman.h"
#include "interactions/Snowman.h"
#include "interactions/Pixie.h"
#include "interactions/ExternalRules.h"
#include "interactions/Thor.h"
#include "Service.h"
#include "InteractionEffectFrames.h"
#include "DesktopArena.h"
#include "StatusPage.h"
#include <QBuffer>
#include <QSaveFile>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QSpinBox>
#include <QFormLayout>
#include <QDialog>
#include <QFontDatabase>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QTabWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPlainTextEdit>
#include <QCryptographicHash>
#include <QDateTime>
#include <QDebug>
#include <QDesktopServices>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QIcon>
#include <QLabel>
#include <QJsonDocument>
#include <QLocalSocket>
#include <QMenu>
#include <QMessageBox>
#include <QInputDialog>
#include <QCursor>
#include <QPainter>
#include <QPixmap>
#include <QScreen>
#include <QShortcut>
#include <QStandardPaths>
#include <QStorageInfo>
#include <QSysInfo>
#include <QTimer>
#include <QUrlQuery>
#include <QUuid>
#include <algorithm>
#include <cmath>
#include <limits>

#ifdef Q_OS_WIN
#include <qt_windows.h>
#endif
namespace dsp {
static QString json(const QJsonValue &v) {
    return QString::fromUtf8(v.isArray()
                                 ? QJsonDocument(v.toArray()).toJson(QJsonDocument::Indented)
                                 : QJsonDocument(v.toObject()).toJson(QJsonDocument::Indented));
}
static CommandResult ok(QString s) {
    return {true, std::move(s)};
}
static CommandResult err(QString s) {
    return {false, std::move(s)};
}
QString Service::dataPath() {
    auto p = qEnvironmentVariable("DSP_DATA_DIR");
    return p.isEmpty() ? QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
                       : QDir(p).absolutePath();
}
void Service::logEvent(const QString &message) {
    QFile file(Service::dataPath() + "/daemon.log");
    if (file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
        file.write(message.toUtf8() + '\n');
}

QString Service::endpoint() {
    const auto identity = QDir::homePath() + "|" + dataPath();
    return "DSP-" + QString(QCryptographicHash::hash(identity.toUtf8(), QCryptographicHash::Sha256)
                                .toHex()
                                .left(24));
}


int Service::unlockedDemonSpeciesCount() const {
    const auto common = config.values["commonEnemyUnlocks"].toArray();
    const auto bosses = config.values["bossUnlocks"].toArray();
    const bool legacy = config.values["legacyCommonEnemyUnlocks"].toBool() &&
        !config.values["checkpointBoss"].toString().isEmpty();
    const int level = protagonistLevel();
    QSet<QString> eligible;
    for (const auto &id : catalog.ids()) {
        const auto *definition = catalog.find(id);
        if (!definition || !definition->combatEligible || id == "DemiFiend") continue;
        if (id == "Pixie" && (config.values["starterPixieGranted"].toBool() ||
                              config.values["campaignStage"].toInt() == 0)) {
            eligible.insert(id);
        } else if (bossSpecies.contains(id) ? bosses.contains(id) :
                   (definition->stats.level <= level && (common.contains(id) || legacy))) {
            eligible.insert(id);
        }
    }
    return int(eligible.size());
}

QStringList Service::availableSpecies() const {
    QStringList living, defeated, locked;
    const auto unlocked = config.values["bossUnlocks"].toArray();
    const auto commonUnlocks = config.values["commonEnemyUnlocks"].toArray();
    const bool legacyCommonUnlocks = config.values["legacyCommonEnemyUnlocks"].toBool();
    const int level = protagonistLevel();
    const bool hasCheckpoint = !config.values["checkpointBoss"].toString().isEmpty();
    const bool enforceCampaignGate = (catalog.find("DemiFiend") || hasCheckpoint) &&
        qEnvironmentVariableIntValue("DSP_BENCHMARK_ALLOW_LOCKED_SUMMONS") != 1;
    for (const auto &unit : manager.instances) {
        if (unit.removing) continue;
        // A completed boss unlock is the compendium entry; the disposable
        // defeated encounter copy must not keep that species locked.
        if (unit.stats.hp <= 0 && bossSpecies.contains(unit.species) && unlocked.contains(unit.species))
            continue;
        // A defeated non-owned encounter copy is historical evidence of an
        // unlocked species, not a dead player summon that needs revival.
        if (unit.stats.hp <= 0 && !unit.playerOwned && commonUnlocks.contains(unit.species))
            continue;
        auto &species = unit.stats.hp > 0 ? living : defeated;
        if (!species.contains(unit.species)) species.append(unit.species);
    }
    for (const auto &id : catalog.ids()) {
        if (id == "DemiFiend") continue;
        const bool starterPixieEligible = id == "Pixie" &&
            (config.values.value("campaignStage").toInt(0) == 0 ||
             config.values.value("starterPixieGranted").toBool());
        const auto *species = catalog.find(id);
        if (!species || !species->combatEligible) {
            locked.append(id);
            continue;
        }
        if (bossSpecies.contains(id)) {
            if (!unlocked.contains(id)) locked.append(id);
            continue;
        }
        if (living.contains(id)) continue;
        // A new campaign starts with the protagonist alone. After the first
        // boss checkpoint, the party can summon catalog entries up to the
        // Demi-Fiend's current level. Existing living members remain usable.
        if (enforceCampaignGate && !starterPixieEligible &&
            (!species || species->stats.level > level ||
             (legacyCommonUnlocks ? !hasCheckpoint : !commonUnlocks.contains(id))))
            locked.append(id);
    }
    return simulation::summonableSpecies(catalog.ids(), living, defeated, locked);
}

QStringList Service::unlockedArenaBosses() const {
    QStringList bosses;
    const auto unlocked=config.values["bossUnlocks"].toArray();
    for (const auto &entry : unlocked) {
        const auto id=entry.toString();
        if (!id.isEmpty() && catalog.find(id)) bosses.append(id);
    }
    return bosses;
}

void Service::recordBossWin(const QString &id) {
    auto unlocked = config.values["bossUnlocks"].toArray();
    if (unlocked.contains(id)) return;
    auto wins = config.values["bossWins"].toObject();
    const int required = int(bossSpecies.count(id));
    const int count = std::clamp(wins.value(id).toInt(), 0, required - 1) + 1;
    wins[id] = count;
    config.values["bossWins"] = wins;
    if (count < required) {
        logEvent(QString("Chefe %1 derrotado (%2/%3)").arg(id).arg(count).arg(required));
        return;
    }
    unlocked.append(id);
    config.values["bossUnlocks"] = unlocked;
    if (auto *entries = panel ? panel->findChild<QListWidget *>("catalogEntries") : nullptr) {
        const auto *species = catalog.find(id);
        auto *item = new QListWidgetItem(species->name + " · " + species->race, entries);
        item->setData(Qt::UserRole, species->id);
    }
    logEvent("Chefe desbloqueado: " + id);
}

void Service::recordCommonEnemyDefeats(const QStringList &enemyIds, bool playerVictory) {
    if (!playerVictory) return;
    auto unlocked = config.values["commonEnemyUnlocks"].toArray();
    bool changed = false;
    for (const auto &instanceId : enemyIds) {
        const auto unit = manager.instances.constFind(instanceId);
        const QString speciesId = unit != manager.instances.cend()
            ? unit->species : encounterSpeciesById.value(instanceId);
        if (speciesId.isEmpty() || !battle.wasDefeated(instanceId) || bossSpecies.contains(speciesId))
            continue;
        const auto *species = catalog.find(speciesId);
        if (!species || !species->combatEligible || unlocked.contains(species->id)) continue;
        unlocked.append(species->id);
        changed = true;
        if (auto *entries = panel ? panel->findChild<QListWidget *>("catalogEntries") : nullptr) {
            auto *item = new QListWidgetItem(species->name + " · " + species->race, entries);
            item->setData(Qt::UserRole, species->id);
        }
        logEvent("Inimigo registrado no compêndio: " + species->id);
    }
    if (changed) {
        config.values["commonEnemyUnlocks"] = unlocked;
        dirty = true;
    }
}

void Service::finishBossProgress() {
    if (!encounterBossId.isEmpty()) {
        if (battle.result() == "Time A venceu") {
            for (const auto &id : encounterBossTeam) recordBossWin(id);
        } else {
            for (const auto &id : temporaryBossIds()) {
                auto boss = manager.instances.find(id);
                if (boss == manager.instances.end()) continue;
                boss->stats.hp = 0;
                manager.play(id, "exorcise");
                battle.completeLevelUp(id);
            }
        }
        config.values["bossStreaks"] = QJsonObject{};
        return;
    }
    const auto old = config.values["bossStreaks"].toObject();
    QJsonObject next;
    const auto winners = battle.result() == "Time A venceu" ? encounterFirst :
                         battle.result() == "Time B venceu" ? encounterSecond : QStringList{};
    recordCommonEnemyDefeats(encounterSecond, battle.result() == "Time A venceu");
    for (const auto &id : winners) {
        const auto unit = manager.instances.constFind(id);
        if (unit != manager.instances.cend() && unit->playerOwned &&
            unit->stats.hp > 0 && !battle.wasDefeated(id))
            next[id] = std::min(BossThreshold, old.value(id).toInt() + 1);
    }
    config.values["bossStreaks"] = next;
}

Service::Service(QObject *p)
    : QObject(p), config(dataPath() + "/config.json"), manager(catalog), battle(manager, catalog),
      lock(dataPath() + "/daemon.lock") {}
Service::~Service() {
    // Release top-level GUI resources while QApplication and its platform
    // integration are still alive, including native Explorer-hosted arenas.
    desktopArena.reset();
    for(auto &hud:turnHud) hud.reset();
    fallingItems.clear();
    sharedSurface.reset();
    drawOverlay.reset();
    stopHerobrineAudio();
    qInfo("DSP_SHUTDOWN destructor begin");
#ifdef Q_OS_WIN
    if (ready) logEvent("DSP_SHUTDOWN destructor begin");
#endif
    interactions.cancelAll(InteractionCancel::Shutdown);
    qInfo("DSP_SHUTDOWN interactions cancelled");
    for (auto *w : windows) {
        qInfo("DSP_SHUTDOWN deleting overlay");
        delete w;
        qInfo("DSP_SHUTDOWN overlay deleted");
    }
    windows.clear();
    for (auto &window : retiredOverlays) if(window) delete window.data();
    retiredOverlays.clear();
    qInfo("DSP_SHUTDOWN retired overlays released");
    qInfo("DSP_SHUTDOWN destructor body complete");
#ifdef Q_OS_WIN
    if (ready) logEvent("DSP_SHUTDOWN destructor body complete");
#endif
}
bool Service::start(QString *error) {
    QDir().mkpath(dataPath());
    if (!lock.tryLock(0)) {
        if (error)
            *error = "DSP já está ativo ou o diretório está bloqueado";
        return false;
    }
    // Select the installation directory, not an individual manifest file.
    // Removing the manifest or all character JSONs must not restore a source roster.
    QString catalogPath = QCoreApplication::applicationDirPath() + "/catalog/demons.json";
    if (const auto overridePath = qEnvironmentVariable("DSP_CATALOG_PATH"); !overridePath.isEmpty()) {
        // Production never reads a legacy monolithic fixture as a roster.
        const QFileInfo selected(overridePath);
        catalogPath = selected.isDir() ? QDir(selected.absoluteFilePath()).filePath("demons.json")
                                       : selected.dir().absoluteFilePath("demons.json");
    }
    else if (!QDir(QFileInfo(catalogPath).absolutePath()).exists() &&
             !QFileInfo::exists(QCoreApplication::applicationDirPath()+"/models"))
        catalogPath = QStringLiteral(JACKFROST_SOURCE_DIR) + "/catalog/demons.json";
    QElapsedTimer catalogLoadTime;
    catalogLoadTime.start();
    qInfo() << "DSP_STARTUP validating catalog" << catalogPath;
    if (!catalog.load(catalogPath, error))
        return false;
    arenaCatalog.load(QFileInfo(catalogPath).absolutePath());
    for(const auto &invalid:itemCatalog.load(QFileInfo(catalogPath).absolutePath()))
        qWarning()<<"DSP invalid item definition:"<<invalid;
    qInfo() << "DSP_STARTUP external arena definitions:" << arenaCatalog.ids().size();
    qInfo() << "DSP_STARTUP catalog validated in ms:" << catalogLoadTime.elapsed();
    if (!config.load(&startupError)) {
        if (error)
            *error = startupError;
        return false;
    }
    manager.limit = config.values["limit"].toInt(8);
    if (!restoreSnapshots(error))
        return false;
    manager.findSpawnPosition = [this](const DemonSpecies &species, QPoint preferred) -> std::optional<QPoint> {
        const auto footprint = OverlayWidget::spawnBounds(species.viewportScale);
        QList<QRect> occupied;
        // Opt-in benchmark mode: retain screen bounds and instance limits, but allow overlap.
        if (qEnvironmentVariableIntValue("DSP_BENCHMARK_ALLOW_OVERLAP") != 1) {
            for (const auto &unit : manager.instances) {
                const auto *definition = catalog.find(unit.species);
                occupied.append(OverlayWidget::spawnBounds(definition->viewportScale).translated(unit.position));
            }
        }
        std::optional<QPoint> best;
        int distance = 0;
        for (const auto *screen : QGuiApplication::screens()) {
            const auto area = spawnZone ? screen->availableGeometry().intersected(*spawnZone) : screen->availableGeometry();
            const auto consider = [&](QPoint point) {
                const auto bounds = footprint.translated(point);
                if (!area.contains(bounds) || std::any_of(occupied.cbegin(), occupied.cend(),
                    [&](const QRect &other) { return other.intersects(bounds); }))
                    return;
                const int score = (point - preferred).manhattanLength();
                if (!best || score < distance) {
                    best = point;
                    distance = score;
                }
            };
            const int left = area.left() - footprint.left();
            const int right = area.right() - footprint.right();
            const int top = area.top() - footprint.top();
            const int bottom = area.bottom() - footprint.bottom();
            if (left > right || top > bottom)
                continue;
            consider(preferred);
            if (distance == 0 && best)
                return best;
            QList<int> xs{left, right}, ys{top, bottom};
            for (const auto &other : occupied) {
                if (!other.intersects(area))
                    continue;
                xs << other.right() + 1 - footprint.left() << other.left() - 1 - footprint.right();
                ys << other.bottom() + 1 - footprint.top() << other.top() - 1 - footprint.bottom();
            }
            if (left <= right && top <= bottom) {
                xs << std::clamp(preferred.x(), left, right);
                ys << std::clamp(preferred.y(), top, bottom);
            }
            std::sort(xs.begin(), xs.end());
            xs.erase(std::unique(xs.begin(), xs.end()), xs.end());
            std::sort(ys.begin(), ys.end());
            ys.erase(std::unique(ys.begin(), ys.end()), ys.end());
            for (int x : xs) {
                if (x < left || x > right)
                    continue;
                for (int y : ys) {
                    if (y >= top && y <= bottom && (!best || (QPoint(x, y) - preferred).manhattanLength() < distance))
                        consider({x, y});
                }
            }
        }
        return best;
    };
    if (!initializeCampaign(error))
        return false;
    server.setSocketOptions(QLocalServer::UserAccessOption);
    QLocalServer::removeServer(endpoint());
    if (!server.listen(endpoint())) {
        if (error)
            *error = server.errorString();
        return false;
    }
    connect(&server, &QLocalServer::newConnection, this, [this] {
        while (auto *s = server.nextPendingConnection()) {
            auto buffer = std::make_shared<QByteArray>();
            auto done = std::make_shared<bool>(false);
            QTimer::singleShot(5000, s, [s] { s->disconnectFromServer(); });
            connect(s, &QLocalSocket::disconnected, s, &QObject::deleteLater);
            const auto receive = [this, s, buffer, done] {
                if (*done)
                    return;
                buffer->append(s->readAll());
                if (buffer->size() > 65536) {
                    *done = true;
                    s->disconnectFromServer();
                    return;
                }
                if (!buffer->contains('\n'))
                    return;
                *done = true;
                QJsonParseError pe;
                auto d = QJsonDocument::fromJson(buffer->left(buffer->indexOf('\n')), &pe);
                CommandResult r = err("Requisição local JSON inválida");
                if (!pe.error && d.isArray()) {
                    QStringList args;
                    bool valid = d.array().size() <= 128;
                    for (auto v : d.array()) {
                        valid = valid && v.isString();
                        args << v.toString();
                    }
                    if (valid)
                        r = execute(args);
                }
                s->write(QJsonDocument(QJsonObject{{"ok", r.ok}, {"text", r.text}})
                             .toJson(QJsonDocument::Compact) +
                         '\n');
                s->disconnectFromServer();
            };
            connect(s, &QLocalSocket::readyRead, this, receive);
            // On Windows the named pipe can already contain data when accepted.
            if (s->bytesAvailable())
                receive();
        }
    });
    if (QSystemTrayIcon::isSystemTrayAvailable()) {
        tray = new QSystemTrayIcon(QIcon(":/icons/dsp.ico"), this);
        auto *menu = new QMenu;
        menu->addAction("Abrir painel", this, &Service::showPanel);
        menu->addAction("Abrir terminal", this, [this] {
            auto *terminal = new QDialog;
            terminal->setAttribute(Qt::WA_DeleteOnClose);
            terminal->setWindowTitle("DSP — Terminal");
            terminal->resize(650, 420);
            auto *layout = new QVBoxLayout(terminal);
            auto *output = new QPlainTextEdit(terminal);
            output->setReadOnly(true);
            output->setMaximumBlockCount(2000);
            output->setPlainText("DSP — digite help para ver os comandos.");
            layout->addWidget(output);
            auto *input = new QLineEdit(terminal);
            input->setPlaceholderText("DSP>");
            layout->addWidget(input);
            connect(input, &QLineEdit::returnPressed, terminal, [this, input, output] {
                const auto line = input->text().trimmed();
                if (line.isEmpty())
                    return;
                input->clear();
                QString error;
                const auto args = tokenize(line, &error);
                output->appendPlainText("DSP> " + line);
                output->appendPlainText(error.isEmpty() ? execute(args).text : error);
            });
            terminal->show();
            input->setFocus();
        });
        auto *pause = menu->addAction("Pausar todos");
        pause->setCheckable(true);
        connect(pause, &QAction::triggered, this, &Service::setPaused);
        auto *hide = menu->addAction("Ocultar demônios");
        hide->setCheckable(true);
        connect(hide, &QAction::triggered, this, &Service::setDemonsHidden);
        auto *cancelBattle = menu->addAction("Cancelar batalha", this, [this] {
            execute({"battle", "cancel"});
        });
        connect(menu, &QMenu::aboutToShow, this, [this, pause, hide, cancelBattle] {
            pause->setChecked(paused);
            hide->setChecked(demonsHidden);
            cancelBattle->setEnabled(battle.active() || !herobrineIntroParty.isEmpty());
        });
        menu->addAction("Encerrar DSP", this, [this] { execute({"quit"}); });
        tray->setContextMenu(menu);
        connect(tray, &QObject::destroyed, menu, &QObject::deleteLater);
        tray->show();
    }
    auto *stacking = new QTimer(this);
    connect(stacking, &QTimer::timeout, this, [this] {
        if (demonsHidden)
            return;
        for (auto *window : windows) {
            if (!window->isVisible())
                continue;
#ifdef Q_OS_WIN
            SetWindowPos(reinterpret_cast<HWND>(window->winId()), HWND_TOPMOST, 0, 0, 0, 0,
                         SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_NOOWNERZORDER);
#endif
        }
    });
    stacking->start(500);
    configureInteractions();
    clock.start();
    randomSchedule.start(0);
    const bool controlledBenchmark = qEnvironmentVariableIntValue("DSP_BENCHMARK_CONTROLLED") == 1;
    if (controlledBenchmark)
        qInfo() << "DSP_BENCHMARK controlled startup, restored instances:" << manager.instances.size();
    if (manager.instances.isEmpty() && !controlledBenchmark &&
        qEnvironmentVariableIntValue("DSP_DEFAULT_STARTUP_SPAWN") == 1) {
        const auto pool = availableSpecies();
        if (!pool.isEmpty()) {
            const auto id = summonAtDefaultPosition(pool.at(
                QRandomGenerator::global()->bounded(int(pool.size()))), error);
            if (!id.isEmpty())
                dirty = true;
        }
    }
    if (error)
        error->clear();
    auto *t = new QTimer(this);
    connect(t, &QTimer::timeout, this, &Service::tick);
    t->start(33);
    auto *persist = new QTimer(this);
    connect(persist, &QTimer::timeout, this, [this] {
        if (dirty)
            save();
    });
    persist->start(2000);
    connect(qApp, &QCoreApplication::aboutToQuit, this, [this] {
        qInfo("DSP_SHUTDOWN aboutToQuit save begin");
        save();
        qInfo("DSP_SHUTDOWN aboutToQuit save complete");
    });
    ready = true;
    syncWindows();
    qInfo() << "DSP_STARTUP ready in ms:" << catalogLoadTime.elapsed();
    return true;
}
void Service::setPaused(bool enabled) {
    if (paused == enabled)
        return;
    if (enabled)
        pausedAt = clock.elapsed();
    else
        pausedDuration += clock.elapsed() - pausedAt;
    paused = enabled;
    refreshPanel();
}

void Service::setDemonsHidden(bool enabled) {
    demonsHidden = enabled;
    if(enabled) for(auto &item:fallingItems) item->window->hide();
    refreshSharedPresentation();
    syncTurnHud();
    if (drawOverlay)
        drawOverlay->setVisible(!enabled);
}

QString Service::battleReportText() const {
    QStringList rows{battle.result(), QString("Ações de batalha: %1").arg(battle.turn())};
    BattleReport total;
    auto participants = QSet<QString>(battleNames.keyBegin(), battleNames.keyEnd());
    for (auto it = battle.reports.cbegin(); it != battle.reports.cend(); ++it)
        participants.insert(it.key());
    auto ids = participants.values();
    ids.sort();
    for (const auto &id : ids) {
        const auto report = battle.reports.value(id);
        total.damage += report.damage;
        total.healing += report.healing;
        total.revives += report.revives;
        total.gained += report.gained;
        total.spent += report.spent;
        const QString name = battleNames.value(id, "Combatente");
        rows << QString("%1 · %2 | dano %3 | recebido %4 | cura %5 | revives %6 | ícones +%7 / gastos %8")
            .arg(name, id).arg(report.damage).arg(report.received).arg(report.healing)
            .arg(report.revives).arg(report.gained).arg(report.spent);
    }
    rows.insert(2, QString("Dano %1 · HP curado %2 · Ressurreições %3 · Ícones convertidos %4 / gastos %5")
        .arg(total.damage).arg(total.healing).arg(total.revives).arg(total.gained).arg(total.spent));
    return rows.join('\n');
}

void Service::refreshPanel() {
    if (!panel || !panel->isVisible())
        return;
    QString status = "Área de trabalho";
    if (paused)
        status = "Simulação pausada";
    else if (battle.active()) {
        const auto actor = manager.instances.constFind(battle.currentActor());
        const auto name = actor == manager.instances.cend() ? QStringLiteral("…") :
            catalog.find(actor->species)->name;
        status = QString("Time %1 · Vez de %2").arg(battle.activeTeam() ? "B" : "A", name);
        if (battle.awaitingManual())
            status += " · Aguardando movimento";
    } else if (battle.busy())
        status = "Encerrando batalha";
    const auto streaks = config.values["bossStreaks"].toObject();
    int streak = 0;
    for (auto it = streaks.begin(); it != streaks.end(); ++it)
        if (manager.instances.contains(it.key()))
            streak = std::max(streak, it.value().toInt());
    const auto unlocked = config.values["bossUnlocks"].toArray();
    manualButton->setEnabled(!paused && battle.awaitingManual());
    if (!battle.active()) {
        int total = 0, completed = 0;
        const auto ids = catalog.ids();
        for (const auto &id : ids) {
            if (!bossSpecies.contains(id)) continue;
            ++total;
            if (unlocked.contains(id)) ++completed;
        }
        if (completed < total)
            status += QString(" · Chefes: %1/%2 · Sequência: %3/%4")
                          .arg(completed).arg(total).arg(std::min(streak, BossThreshold)).arg(BossThreshold);
    }
    if (panelStatus->text() != status)
        panelStatus->setText(status);

    QStringList rows;
    for (const auto &unit : std::as_const(manager.instances)) {
        if (unit.removing || unit.stats.hp <= 0)
            continue;
        const auto &id = unit.id;
        const int team = assignedTeams.value(id);
        rows << QString("%1 · %2 · Nv. %3 · %4").arg(id, catalog.find(unit.species)->name).arg(unit.stats.level).arg(
            team == 1 ? "Time A" : team == 2 ? "Time B" : "Sem time");
    }
    if (rows == activeRows)
        return;
    const auto *selection = activeDemons->currentItem();
    const auto id = selection ? selection->text().section(" · ", 0, 0) : QString();
    activeDemons->clear();
    activeDemons->addItems(rows);
    for (int i = 0; i < rows.size(); ++i)
        if (rows[i].section(" · ", 0, 0) == id)
            activeDemons->setCurrentRow(i);
    activeRows = rows;
}

void Service::openDemonStatus(const DemonSpecies &species, const DemonInstance *unit) {
    const auto fail = [this] {
        QMessageBox::warning(panel.get(), "Atributos", "Não foi possível abrir a ficha no navegador.");
    };
    const QString key = species.id + "|" + (unit ? unit->id : QString());
    const QString folder = QDir(dataPath()).filePath("fichas/" + QString::fromLatin1(
        QCryptographicHash::hash(key.toUtf8(), QCryptographicHash::Sha256).toHex()));
    if (!QDir().mkpath(folder))
        return fail();

    QImage portrait;
    if (!species.portrait.isEmpty()) {
        if (!portrait.load(QDir(QCoreApplication::applicationDirPath()).filePath(species.portrait)))
            portrait.load(QDir(QStringLiteral(JACKFROST_SOURCE_DIR)).filePath(species.portrait));
    }
    if (portrait.isNull() && unit && !species.model.endsWith(".png", Qt::CaseInsensitive)) {
        if (auto *window = windows.value(unit->id); window && window->isVisible()) {
            portrait = window->currentSprite;
            if (portrait.isNull() && window->rendererReady())
                portrait = window->grabFramebuffer();
        }
    }
    if (portrait.isNull() && species.model.endsWith(".png", Qt::CaseInsensitive)) {
        const auto idle = species.spriteActions.value("idle").toArray();
        if (!idle.isEmpty()) {
            SpriteAction::Frame meta;
            portrait = SpriteAction::loadFrame(idle.first(), QDir(QCoreApplication::applicationDirPath()), QDir(QStringLiteral(JACKFROST_SOURCE_DIR)), meta);
        }
        if (portrait.isNull() && !portrait.load(QDir(QCoreApplication::applicationDirPath()).filePath(species.model)))
            portrait.load(QDir(QStringLiteral(JACKFROST_SOURCE_DIR)).filePath(species.model));
    }
    if (portrait.isNull() && !species.model.endsWith(".png", Qt::CaseInsensitive)) {
        const QString path = "catalog/portraits/" + species.id + ".png";
        if (!portrait.load(QDir(QCoreApplication::applicationDirPath()).filePath(path)))
            portrait.load(QDir(QStringLiteral(JACKFROST_SOURCE_DIR)).filePath(path));
    }
    if (portrait.isNull() && !species.model.isEmpty() &&
        !species.model.endsWith(".png", Qt::CaseInsensitive)) {
        OverlayWidget preview;
        preview.setAttribute(Qt::WA_DontShowOnScreen);
        preview.setProperty("previewTimeMs", 2400);
        preview.setVisualSettings(species.visual);
        preview.setModelPath(species.model, species.isStatic(), species.pitch, species.yaw,
                             species.clipPath, species.renderSize, species.viewportScale,
                             species.animationClips, species.size, species.targetHeightPx,
                             config.values["desktopScale"].toDouble(1.));
        preview.show();
        if (preview.rendererReady())
            portrait = preview.grabFramebuffer();
    }
    QByteArray png;
    QBuffer buffer(&png);
    buffer.open(QIODevice::WriteOnly);
    if (!portrait.isNull())
        portrait.save(&buffer, "PNG");
    const QString image = png.isEmpty() ? QString() :
        QStringLiteral("data:image/png;base64,") + QString::fromLatin1(png.toBase64());

    for (const bool lore : {true, false}) {
        QSaveFile page(QDir(folder).filePath(lore ? "lore.html" : "status.html"));
        const auto bytes = demonPage(species, unit, image, lore).toUtf8();
        if (!page.open(QIODevice::WriteOnly) || page.write(bytes) != bytes.size() || !page.commit())
            return fail();
    }
    const auto url = QUrl::fromLocalFile(QDir(folder).filePath("status.html"));
#ifdef Q_OS_LINUX
    const auto opener = QStandardPaths::findExecutable("xdg-open");
    const auto showLocal = [this, url] {
        auto *dialog = new QDialog(panel.get());
        dialog->setAttribute(Qt::WA_DeleteOnClose);
        dialog->setWindowTitle("Ficha do demônio");
        dialog->resize(760, 620);
        auto *layout = new QVBoxLayout(dialog);
        auto *view = new QTextBrowser(dialog);
        view->setSource(url);
        layout->addWidget(view);
        dialog->show();
    };
    if (opener.isEmpty()) {
        showLocal();
        return;
    }
    auto *process = new QProcess(this);
    auto environment = QProcessEnvironment::systemEnvironment();
    auto libraryPaths = environment.value("LD_LIBRARY_PATH").split(':', Qt::SkipEmptyParts);
    libraryPaths.removeAll(QDir(QCoreApplication::applicationDirPath()).filePath("lib"));
    if (libraryPaths.isEmpty())
        environment.remove("LD_LIBRARY_PATH");
    else
        environment.insert("LD_LIBRARY_PATH", libraryPaths.join(':'));
    environment.remove("QT_PLUGIN_PATH");
    process->setProcessEnvironment(environment);
    connect(process, &QProcess::errorOccurred, this,
            [process, showLocal](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            showLocal();
            process->deleteLater();
        }
    });
    connect(process, &QProcess::finished, this,
            [process, showLocal](int code, QProcess::ExitStatus status) {
        if (code || status != QProcess::NormalExit)
            showLocal();
        process->deleteLater();
    });
    process->start(opener, {url.toLocalFile()});
#else
    if (!QDesktopServices::openUrl(url))
        fail();
#endif
}

void Service::showPanel() {
    if (!panel) {
        panel = std::make_unique<QDialog>();
        panel->setWindowTitle("DSP — Painel");
        panel->resize(760, 540);
        auto *layout = new QVBoxLayout(panel.get());
        auto *heading = new QLabel("DEVIL SUMMONING PROGRAM", panel.get());
        heading->setObjectName("dspHeader");
        layout->addWidget(heading);
        panelStatus = new QLabel(panel.get());
        panelStatus->setObjectName("dspStatus");
        layout->addWidget(panelStatus);
        auto *tabs = new QTabWidget(panel.get());
        layout->addWidget(tabs);
        auto *catalogTab = new QWidget(tabs);
        tabs->addTab(catalogTab, "CATÁLOGO");
        auto *catalogLayout = new QVBoxLayout(catalogTab);
        auto *search = new QLineEdit(catalogTab);
        search->setPlaceholderText("Buscar por nome, raça ou ID");
        catalogLayout->addWidget(search);
        auto *entries = new QListWidget(catalogTab);
        entries->setObjectName("catalogEntries");
        entries->setSortingEnabled(true);
        catalogLayout->addWidget(entries);
        for (const auto &id : availableSpecies()) {
            const auto *species = catalog.find(id);
            auto *item = new QListWidgetItem(QString("%1 · %2").arg(species->name, species->race), entries);
            item->setData(Qt::UserRole, id);
        }
        connect(search, &QLineEdit::textChanged, this, [entries](const QString &query) {
            for (int i = 0; i < entries->count(); ++i) {
                auto *item = entries->item(i);
                item->setHidden(!item->text().contains(query.trimmed(), Qt::CaseInsensitive) &&
                    !item->data(Qt::UserRole).toString().contains(query.trimmed(), Qt::CaseInsensitive));
            }
        });
        auto summon = [this, entries] {
            const auto *item = entries->currentItem();
            if (!item || item->isHidden())
                return;
            const auto result = execute({"summon", item->data(Qt::UserRole).toString()});
            if (!result.ok)
                QMessageBox::information(panel.get(), "Invocar", result.text);
            refreshPanel();
        };
        auto *invoke = new QPushButton("Invocar", catalogTab);
        invoke->setObjectName("invoke");
        catalogLayout->addWidget(invoke);
        connect(invoke, &QPushButton::clicked, this, summon);
        connect(entries, &QListWidget::itemDoubleClicked, this, summon);
        auto *catalogStatus = new QPushButton("Ver atributos", catalogTab);
        catalogStatus->setEnabled(false);
        catalogLayout->addWidget(catalogStatus);
        const auto updateCatalogStatus = [entries, catalogStatus] {
            const auto *item = entries->currentItem();
            catalogStatus->setEnabled(item && !item->isHidden());
        };
        connect(entries, &QListWidget::currentItemChanged, this, updateCatalogStatus);
        connect(search, &QLineEdit::textChanged, this, updateCatalogStatus);
        connect(catalogStatus, &QPushButton::clicked, this, [this, entries] {
            const auto *item = entries->currentItem();
            if (item && !item->isHidden())
                if (const auto *species = catalog.find(item->data(Qt::UserRole).toString()))
                    openDemonStatus(*species);
        });
        auto *teamsTab = new QWidget(tabs);
        tabs->addTab(teamsTab, "ATIVOS");
        auto *teamsLayout = new QVBoxLayout(teamsTab);
        activeDemons = new QListWidget(teamsTab);
        teamsLayout->addWidget(activeDemons);
        auto *activeStatus = new QPushButton("Ver atributos", teamsTab);
        activeStatus->setEnabled(false);
        teamsLayout->addWidget(activeStatus);
        connect(activeDemons, &QListWidget::currentItemChanged, this,
                [activeStatus](const QListWidgetItem *item) { activeStatus->setEnabled(item); });
        connect(activeStatus, &QPushButton::clicked, this, [this] {
            if (const auto *item = activeDemons->currentItem()) {
                const auto unit = manager.instances.constFind(item->text().section(" · ", 0, 0));
                if (unit != manager.instances.cend())
                    if (const auto *species = catalog.find(unit->species))
                        openDemonStatus(*species, &unit.value());
            }
        });
        auto *row = new QHBoxLayout;
        teamsLayout->addLayout(row);
        const QStringList labels{"Sem time", "Time A", "Time B", "Batalhar"};
        for (int i = 0; i < labels.size(); ++i) {
            auto *button = new QPushButton(labels[i], teamsTab);
            button->setObjectName(QStringList{"noTeam", "teamA", "teamB", "fight"}[i]);
            row->addWidget(button);
            connect(button, &QPushButton::clicked, this, [this, i] {
                const auto *item = activeDemons->currentItem();
                if (!item && i < 3)
                    return;
                const auto id = item ? item->text().section(" · ", 0, 0) : QString();
                const auto result = handleTeamMenu(id, i < 3 ? QString("assign-team-%1").arg(i) :
                                                               QString("battle-assigned"));
                if (!result.ok)
                    QMessageBox::information(panel.get(), "Times", result.text);
                refreshPanel();
            });
        }
        auto *dismiss = new QPushButton("Dispensar", teamsTab);
        row->insertWidget(3, dismiss);
        connect(dismiss, &QPushButton::clicked, this, [this] {
            const auto *item = activeDemons->currentItem();
            if (!item)
                return;
            const auto result = execute({"exorcise", item->text().section(" · ", 0, 0)});
            if (!result.ok)
                QMessageBox::information(panel.get(), "Dispensar", result.text);
            refreshPanel();
        });
        manualButton = new QPushButton("Escolher movimento", teamsTab);
        teamsLayout->addWidget(manualButton);
        connect(manualButton, &QPushButton::clicked, this, [this] {
            chooseManualMove(battle.currentActor());
        });
        auto *report = new QPlainTextEdit(tabs);
        report->setReadOnly(true);
        tabs->addTab(report, "RESULTADO");
        connect(tabs, &QTabWidget::currentChanged, this, [this, tabs, report](int index) {
            if (tabs->widget(index) == report)
                report->setPlainText(lastBattleReport.isEmpty() ? QStringLiteral("Nenhuma batalha concluída.") :
                                                               lastBattleReport);
        });
        auto *controls = new QHBoxLayout;
        layout->addLayout(controls);
        auto *pause = new QCheckBox("Pausar todos", panel.get());
        auto *hide = new QCheckBox("Ocultar demônios", panel.get());
        auto *settings = new QWidget(tabs);
        tabs->addTab(settings, "INTERAÇÕES");
        auto *settingsLayout = new QVBoxLayout(settings);
        auto *form = new QFormLayout;
        settingsLayout->addLayout(form);
        auto *intensity = new QComboBox(settings);
        intensity->addItems({"Baixa", "Média", "Alta"});
        const QStringList intensityKeys{"low", "medium", "high"};
        intensity->setCurrentIndex(intensityKeys.indexOf(config.values["interactionIntensity"].toString()));
        form->addRow("Intensidade visual", intensity);
        auto *limit = new QSpinBox(settings);
        limit->setRange(1, 32);
        limit->setValue(config.values["interactionLimit"].toInt(3));
        form->addRow("Interações simultâneas", limit);
        connect(intensity, &QComboBox::currentIndexChanged, this, [this, intensityKeys](int index) {
            config.values["interactionIntensity"] = intensityKeys.value(index, "medium");
            dirty = true;
            save();
        });
        connect(limit, &QSpinBox::valueChanged, this, [this](int value) {
            config.values["interactionLimit"] = value;
            dirty = true;
            save();
        });
        auto *desktopActions = new QCheckBox("Minimizar janelas por interação", panel.get());
        desktopActions->setChecked(config.values["allowDesktopActions"].toBool(true));
        form->addRow(desktopActions);
        connect(desktopActions, &QCheckBox::clicked, this, [this](bool enabled) {
            config.values["allowDesktopActions"] = enabled;
            dirty = true;
            save();
        });
        auto *arenaTab = new QWidget(tabs);
        tabs->addTab(arenaTab, "CENÁRIOS");
        auto *arenaLayout = new QVBoxLayout(arenaTab);
        auto *arenaForm = new QFormLayout;
        arenaLayout->addLayout(arenaForm);
        auto *arenaChoice = new QComboBox(arenaTab);
        // Preview ordinary arenas just as before; no compiled list.
        for (const auto &id : arenaCatalog.available())
            arenaChoice->addItem(arenaCatalog.find(id)->name,id);
        arenaForm->addRow("Cenário", arenaChoice);
        auto *preview = new QPushButton("Mostrar prévia", arenaTab);
        auto *closePreview = new QPushButton("Fechar prévia", arenaTab);
        auto *arenaStatus = new QLabel(arenaTab);
        arenaStatus->setWordWrap(true);
        arenaLayout->addWidget(preview);
        arenaLayout->addWidget(closePreview);
        arenaLayout->addWidget(arenaStatus);
        arenaLayout->addStretch();
        connect(preview, &QPushButton::clicked, this, [this, arenaChoice, arenaStatus] {
            if (interactionPresentationActive()) {
                arenaStatus->setText("Aguarde o fim da batalha e do relatório.");
                return;
            }
            const auto *definition=arenaCatalog.find(arenaChoice->currentData().toString());
            if (!definition) {
                arenaStatus->setText("Nenhum cenário disponível no catálogo.");
                return;
            }
            auto arena = std::make_unique<DesktopArena>(*definition);
            if (!arena->attach()) {
                arenaStatus->setText("A camada de cenários está indisponível nesta sessão.");
                return;
            }
            arena->setProperty("dspArenaPreview", true);
            desktopArena = std::move(arena);
            arenaStatus->setText("Prévia na área de trabalho: " + arenaChoice->currentText());
        });
        connect(closePreview, &QPushButton::clicked, this, [this, arenaStatus] {
            if (desktopArena && desktopArena->property("dspArenaPreview").toBool())
                desktopArena.reset();
            arenaStatus->clear();
        });
        controls->addWidget(pause);
        controls->addWidget(hide);
        connect(pause, &QCheckBox::clicked, this, &Service::setPaused);
        connect(hide, &QCheckBox::clicked, this, &Service::setDemonsHidden);
        pause->setObjectName("pauseDemons");
        hide->setObjectName("hideDemons");
        report->setObjectName("latestBattle");
    }
    panel->findChild<QCheckBox *>("pauseDemons")->setChecked(paused);
    panel->findChild<QCheckBox *>("hideDemons")->setChecked(demonsHidden);
    auto *report = panel->findChild<QPlainTextEdit *>("latestBattle");
    report->setPlainText(lastBattleReport.isEmpty() ? QStringLiteral("Nenhuma batalha concluída.") : lastBattleReport);
    panel->showNormal();
    panel->raise();
    panel->activateWindow();
    refreshPanel();
}

void Service::retireOverlay(OverlayWidget *window) {
    if (!window) return;
    retiredOverlays.removeIf([](const auto &p){return p.isNull();});
    window->hide();
    retiredOverlays.append(QPointer<OverlayWidget>(window));
    window->deleteLater();
}

void Service::refreshSharedPresentation() {
    for (auto it=windows.cbegin();it!=windows.cend();++it) {
        if (auto *window=it.value())
            ensureDesktopWindowVisible(*window,!demonsHidden && battle.status(it.key())!="absence");
    }
    if (sharedSurface) {
        if (demonsHidden) {
            sharedSurface->setExternalPainter({});
            sharedSurface->refresh({});
        } else {
            sharedSurface->refresh(windows);
        }
    }
}

void Service::syncWindows() {
    if (qEnvironmentVariableIntValue("DSP_CAMPAIGN_SIMULATION") == 1)
        return;
    if (!sharedSurface) sharedSurface=std::make_unique<SharedDesktopSurface>();
    // Existing characters remain visible during the music-only introduction;
    // new battle overlays and the arena are not created until the reveal.
    if (!herobrineIntroParty.isEmpty()) {
        refreshSharedPresentation();
        return;
    }
    syncTurnHud();
    for (auto it = windows.begin(); it != windows.end();) {
        if (!manager.instances.contains(it.key())) {
            assignedTeams.remove(it.key());
            crashMotion.remove(it.key());
            retireOverlay(it.value());
            it = windows.erase(it);
        } else
            ++it;
    }
    for (auto it = manager.instances.begin(); it != manager.instances.end(); ++it) {
        const auto id = it.key();
        auto &d = it.value();
        const QString battleForm = battle.battleForm(id);
        QString appearance = battleForm.isEmpty() ? d.species : battleForm;
        if (battleForm.isEmpty() && !interactionPresentationActive()) {
            for (auto status = interactionStatuses.constFind(id);
                 status != interactionStatuses.cend() && status.key() == id; ++status)
                if (status->type == InteractionEffect::Disguise && catalog.find(status->variant))
                    appearance = status->variant;
        }
        const bool crash = d.species == "Crash";
        const auto prefs = crash ? config.values["crash"].toObject() : QJsonObject{};
        QString skin = QStringLiteral("original");
        int size = 1;
        if (crash) {
            static const QStringList skins{"original", "crash2", "bluey", "greeny", "reddy"};
            skin = prefs.value("skin").toString("original");
            if (!skins.contains(skin))
                skin = "original";
            size = std::clamp(prefs.value("size").toInt(1), 0, 3);
        }
        const auto *appearanceSpecies = catalog.find(appearance);
        const auto visual = appearance == d.species ? appearanceSpecies->gearVisual(d.stats.level) : QJsonObject{};
        const auto model = visual.value("model").toString(appearanceSpecies->model);
        const auto texture = visual.value("texture").toString(visual.value("skin").toString());
        // Empty gear objects serialize to "{}"; avoid a JSON document and
        // UTF-8 conversion for the common no-gear case on every tick.
        const double desktopScale=config.values["desktopScale"].toDouble(1.);
        const QString appearanceKey = (crash ? appearance + skin + QString::number(size) :
            appearance + (visual.isEmpty() ? QStringLiteral("{}") :
                QString::fromUtf8(QJsonDocument(visual).toJson(QJsonDocument::Compact)))) +
            QStringLiteral("|desktopScale=")+QString::number(desktopScale);
        if (auto *old = windows.value(id); old && old->property("dspAppearance").toString() != appearanceKey &&
            !old->isDragging()) {
            retireOverlay(old);
            windows.remove(id);
        }
        if (!windows.contains(id)) {
            auto *w = new OverlayWidget;
            w->setProperty("_dspSharedProducer",true);
            w->setWindowOpacity(0.);
            w->setProperty("dspAppearance", appearanceKey);
            windows[id] = w;
            const auto *s = catalog.find(appearance);
            const float crashSizes[] = {.74F, 1.F, 1.22F, 1.42F};
            w->setModelPath(crash ? "models/Crash/" + skin + ".glb" : model, s->isStatic(),
                            s->pitch, s->yaw, s->clipPath, s->renderSize * (crash ? crashSizes[size] : 1.F),
                            s->viewportScale * (crash ? std::max(1.F, crashSizes[size]) : 1.F),
                            s->animationClips, s->size, s->targetHeightPx, desktopScale);
            w->setVisualSettings(s->visual);
            w->setSpriteDefinitions(s->spriteActions, s->moveAnimations);
            w->gearTexture = texture;
            w->setInteractionAnchors(s->interaction);
            w->demonName = s->name;
            w->setWindowTitle("DSP · " + s->name + " · " + id);
            if (!d.manuallyPlaced)
                d.position = OverlayWidget::constrainPosition(d.position, nullptr, s->viewportScale);
            w->setDesktopPosition(d.position);
            if (d.revivalPending) {
                w->showBattleEffect("revive");
                d.revivalPending = false;
            }
            if (d.species == "Snowman")
                w->onClick = [this, id] {
                    if (mode == "normal" && !wanderBlocked()) {
                        const QStringList gestures{"jump", "thumbs", "wave"};
                        manager.play(id, gestures[QRandomGenerator::global()->bounded(3)]);
                    }
                };
            const auto publishInput = [this, id](InteractionEventType type) {
                if (!interactionPresentationActive())
                    interactions.publish({type, id, id});
            };
            if (d.species != "Snowman")
                w->onClick = [publishInput] { publishInput(InteractionEventType::Click); };
            if (crash)
                w->onClick = [this, id] {
                    if (mode == "normal")
                        crashAction(id, manager.instances.value(id).animation.state() == "sleep" ? "stretch" : "spin");
                };
            w->onDoubleClick = [publishInput] { publishInput(InteractionEventType::DoubleClick); };
            w->onDragStart = [publishInput] { publishInput(InteractionEventType::DragStart); };
            w->onDragEnd = [publishInput] { publishInput(InteractionEventType::DragEnd); };
            w->onSummonPositionCalibrated = [this,id](QPoint logical) {
                auto unit=manager.instances.find(id);
                if(unit==manager.instances.end()) return;
                unit->position=logical;
                unit->pet={};
                dirty=true;
            };
            w->onMoved = [this, id, crash](QPoint position) {
                auto unit = manager.instances.find(id);
                if (unit == manager.instances.end())
                    return;
                const QPoint logical = position + windows.value(id)->canvasOriginOffset();
                if (unit->position != logical && battle.encounterTeam(id) &&
                    (battle.active() || battle.busy()))
                    facingDragChanged = true;
                unit->position = logical;
                unit->manuallyPlaced = true;
                unit->pet = {};
                unit->wanderClip.clear();
                if (crash) {
                    auto &motion = crashMotion[id];
                    motion.arrived = true;
                    motion.flying = false;
                    motion.velocity = {};
                    motion.destination.reset();
                }
                dirty = true;
            };
            w->onCommand = [this](const QString &line) {
                QString e;
                auto args = tokenize(line, &e);
                return e.isEmpty() ? execute(args).text : e;
            };
            w->onAction = [this, id](const QString &a) {
                if (a.startsWith("crash-")) {
                    crashAction(id, a.mid(6));
                    return;
                }
                if (a == "skip-unlock") {
                    const auto *clicked=windows.value(id);
                    if (!clicked || clicked->activeUnlockNotice().isEmpty()) return;
                    const qint64 now=simulationTime();
                    for (const auto &fighter : battle.postBattlePending()) {
                        if (reportUntil.contains(fighter)) continue;
                        if (auto *window=windows.value(fighter)) {
                            const auto report=battle.reports.value(fighter);
                            window->setUnlockNotice({});
                            window->battleReport=QString("Dano causado: %1\nDano recebido: %2\nHP curado: %3\nRessurreições: %4\nÍcones convertidos: %5\nÍcones gastos: %6")
                                .arg(report.damage).arg(report.received).arg(report.healing)
                                .arg(report.revives).arg(report.gained).arg(report.spent);
                            window->setLevelEffect(.73F,false,true);
                            reportUntil[fighter]=now+20000;
                        }
                    }
                    return;
                }
                if (a == "dismiss-report") {
                    const auto pending = battle.postBattlePending();
                    for (const auto &fighter : pending) {
                        if (auto *window = windows.value(fighter)) {
                            window->battleReport.clear();
                            window->setUnlockNotice({});
                            window->setLevelEffect(0, false, false);
                        }
                        battle.completeLevelUp(fighter);
                    }
                    reportUntil.clear();
                    levelEffectStarts.clear();
                    return;
                }
                if (a.startsWith("snow-")) {
                    if (!wanderBlocked() && manager.instances.value(id).species == "Snowman")
                        manager.play(id, a.mid(5));
                    return;
                }
                if (a == "manual-move") {
                    chooseManualMove(id);
                    return;
                }
                if (a.startsWith("tactic-") && !battle.active() && !battle.busy() &&
                    manager.instances.contains(id)) {
                    manager.instances[id].tactic = a.mid(7);
                    dirty = true;
                    return;
                }
                if (a.startsWith("assign-team-") || a == "battle-assigned") {
                    const auto result = handleTeamMenu(id, a);
                    if (!result.ok)
                        QMessageBox::information(nullptr, "DSP", result.text);
                    return;
                }
                if (a == "wander-toggle") {
                    execute({"wander", id, manager.instances.value(id).wander ? "off" : "on"});
                    return;
                }
                if (a == "panel") {
                    showPanel();
                    return;
                }
                if (a == "quit") {
                    execute({"quit"});
                    return;
                }
                if (a == "battle-select") {
                    if (selected.isEmpty()) {
                        selected = id;
                        logEvent("Primeiro combatente selecionado");
                    } else {
                        auto r = execute({"battle", selected, id, "auto"});
                        selected.clear();
                        logEvent(r.text);
                    }
                    return;
                }
                auto r = execute({a, id});
                if (!r.ok)
                    logEvent(r.text);
            };
            // Window-scoped shortcuts only. No global keyboard capture.
            configureShortcuts(w);
            if (!demonsHidden)
                w->show();
        }
        auto *w = windows[id];
        const auto *definition = catalog.find(d.species);
        const bool wandering = crash || (config.values["wander"].toBool(true) && d.wander);
        w->setWanderPose(d.pet.velocity, definition->airborne && wandering &&
            d.pet.phase != WanderState::Paused, wandering, d.wander);
        w->setBattleMenu(d.tactic, battle.active() || battle.busy(),
                         battle.awaitingManual() && battle.currentActor() == id);
        w->setAssignedTeam(assignedTeams.value(id));
        w->currentTurn = battle.active() && battle.currentActor() == id;
        w->setTeam(battle.displayTeam(id));
        w->setInteractionMode(mode);
        if (!levelEffectStarts.contains(id))
            w->setLevelEffect(0, false, battle.postBattlePending().contains(id));
        float scale = 1.F;
        if (!battle.active())
            for (auto it = interactionStatuses.constFind(id);
                 it != interactionStatuses.cend() && it.key() == id; ++it)
                if (it.value().type == InteractionEffect::Grow) {
                    scale = 1.25F;
                    break;
                }
        if(itemScales.contains(id) && itemScales.value(id).second>simulationTime()) scale*=float(itemScales.value(id).first);
        if (w->interactionScale != scale) {
            w->setInteractionScale(scale);
        }
        QString status = battle.status(id);
        if (!battle.active())
            for (auto it = interactionStatuses.constFind(id);
                 it != interactionStatuses.cend() && it.key() == id; ++it)
                if (it.value().type == InteractionEffect::Infection) {
                    status = "infection";
                    break;
                }
        w->setCombatStatus(status);
        const bool visible = !demonsHidden && status != "absence";
        ensureDesktopWindowVisible(*w,visible);
        w->combatModifiers = battle.combatModifiers(id);
        const bool locomotion = (d.animation.state() == "idle" || (crash && w->isDragging())) && !wanderBlocked() &&
            !w->isDragging() && !d.wanderClip.isEmpty() && d.wanderClip != "idle";
        const auto *species = catalog.find(d.species);
        const int maxHp = d.maxHp(*species);
        const bool lowHpIdle = d.animation.state() == "idle" && d.stats.hp > 0 &&
            d.stats.hp <= maxHp / 2 && species->animationClips.contains("idle_low_hp");
        const QString displayedAction = w->heldHurt ? QStringLiteral("hurt") :
            locomotion ? d.wanderClip : lowHpIdle ? QStringLiteral("idle_low_hp") : d.animation.state();
        const double displayedTime = w->heldHurt ? 0. : locomotion ? std::fmod(d.age, 1.6) :
            lowHpIdle ? std::fmod(d.age, std::max(.001, species->clipDurations.value("idle_low_hp", 2.))) :
            d.animation.time();
        w->setAnimation(displayedAction, displayedTime);
        w->setEffects(config.values["effects"].toBool());
        w->chargedCreeper = d.chargedCreeper;
        w->setVitals(d.stats.hp, maxHp, d.stats.mp, d.maxMp(*species));
        w->setDesktopPosition(d.position);
    }
    // Facing is a property of the encounter, not the current action, HP,
    // animation canvas, or current skill recipient. Only manual movement
    // may redirect an established combatant.
    if (facingEncounter != battle.encounterSerial()) {
        facingEncounter = battle.encounterSerial();
        encounterFacing.clear();
        facingDragChanged = false;
    }
    const bool presenting = battle.active() || battle.busy();
    if (!presenting) encounterFacing.clear();
    const auto center = [&](const DemonInstance &unit) {
        const auto *species = catalog.find(unit.species);
        return QPointF(unit.position + OverlayWidget::spawnBounds(
            species ? species->viewportScale : 1.F).center());
    };
    for (auto it=manager.instances.cbegin(); it!=manager.instances.cend(); ++it) {
        const auto id = it.key();
        auto *w = windows.value(id);
        if (!w) continue;
        const int team = battle.encounterTeam(id);
        const bool engaged = presenting && team != 0;
        if (!engaged) {
            w->setBattleFacing(true, false);
            continue;
        }
        if (!encounterFacing.contains(id) || (facingDragChanged && battle.active())) {
            const QPointF origin = center(it.value());
            double nearest = std::numeric_limits<double>::infinity();
            bool right = encounterFacing.value(id, team == 1);
            for (auto foe=manager.instances.cbegin(); foe!=manager.instances.cend(); ++foe) {
                if (battle.encounterTeam(foe.key()) != 3-team || foe->removing || foe->stats.hp<=0)
                    continue;
                const QPointF delta = center(foe.value()) - origin;
                const double distance = delta.x()*delta.x() + delta.y()*delta.y();
                if (distance < nearest) {
                    nearest = distance;
                    if (delta.x() != 0.) right = delta.x() > 0.;
                }
            }
            encounterFacing[id] = right;
        }
        w->setBattleFacing(encounterFacing.value(id), true);
    }
    facingDragChanged = false;
    refreshSharedPresentation();
}
void Service::configureShortcuts(OverlayWidget *w) {
    for (auto *shortcut : w->findChildren<QShortcut *>())
        delete shortcut;
    const auto shortcuts = config.values["shortcuts"].toObject();
    for (auto it = shortcuts.begin(); it != shortcuts.end(); ++it) {
        auto seq = QKeySequence::fromString(it.value().toString(), QKeySequence::PortableText);
        if (seq.isEmpty())
            continue;
        auto *shortcut = new QShortcut(seq, w);
        shortcut->setContext(Qt::WindowShortcut);
        connect(shortcut, &QShortcut::activated, this,
                [this, m = it.key()] { execute({"mode", m}); });
    }
}
QString Service::summonAtDefaultPosition(const QString &species, QString *error, bool encounterOpponent) {
    if (!encounterOpponent) {
        const auto *definition = catalog.find(species);
        if (definition) {
            for (const auto &unit : manager.instances) {
                if (unit.playerOwned && !unit.removing && unit.species == definition->id) {
                    if (error) *error = "Esta espécie já está invocada.";
                    return {};
                }
            }
        }
    }
    if (!encounterOpponent && species != "DemiFiend") {
        int activeSummons = 0;
        for (const auto &unit : manager.instances)
            activeSummons += unit.playerOwned && unit.species != "DemiFiend" && !unit.removing;
        if (activeSummons >= 3) {
            if (error) *error = "O limite de três demônios aliados foi atingido; exorcise um antes de invocar outro.";
            return {};
        }
    }
    const int slot = manager.instances.size();
    const auto area = QGuiApplication::primaryScreen()->availableGeometry();
    const QPoint position(area.left() + 28 + (slot % 4) * 180, area.bottom() - 403 - (slot / 4) * 35);
    const auto *definition = catalog.find(species);
    if (definition && !encounterOpponent && !availableSpecies().contains(definition->id)) {
        if (error)
            *error = "Esta espécie ainda não foi liberada pela progressão do Demi-Fiend.";
        return {};
    }
    if (definition && definition->id == "DemiFiend" && !protagonistInstanceId().isEmpty()) {
        if (error) *error = "Demi-Fiend já está invocado como protagonista.";
        return {};
    }
    if (definition && !encounterOpponent) {
        auto archived = std::find_if(exorcisedPlayerInstances.begin(), exorcisedPlayerInstances.end(),
            [&](const auto &entry) { return entry.species == definition->id && entry.stats.hp > 0; });
        if (archived != exorcisedPlayerInstances.end()) {
            if (manager.instances.size() >= manager.effectiveLimit()) {
                if (error) *error = "Limite de demônios atingido; nenhum foi criado.";
                return {};
            }
            auto restored = archived.value();
            const auto id = archived.key();
            exorcisedPlayerInstances.erase(archived);
            restored.id = id;
            restored.position = OverlayWidget::constrainPosition(position);
            restored.playerOwned = true;
            restored.removing = false;
            restored.exorciseAfterHurt = false;
            restored.revivalPending = false;
            restored.animation.play("idle", definition->animations, true, 1., true,
                                    definition->clipDurations.value("idle"));
            manager.instances.insert(id, restored);
            assignedTeams[id] = 1;
            return id;
        }
        const bool defeatedOwnedCopy = std::any_of(manager.instances.cbegin(), manager.instances.cend(),
            [&](const auto &entry) {
                return entry.playerOwned && entry.species == definition->id && entry.stats.hp <= 0;
            }) || std::any_of(exorcisedPlayerInstances.cbegin(), exorcisedPlayerInstances.cend(),
            [&](const auto &entry) { return entry.species == definition->id && entry.stats.hp <= 0; });
        if (defeatedOwnedCopy) {
            if (error) *error = "Esta instância aliada foi derrotada e precisa ser revivida antes de voltar à equipe.";
            return {};
        }
    }
    const auto id = manager.summon(species, OverlayWidget::constrainPosition(position), error);
    if (!id.isEmpty()) {
        manager.instances[id].playerOwned = !encounterOpponent;
        auto collision = exorcisedPlayerInstances.find(id);
        if (collision != exorcisedPlayerInstances.end()) {
            auto archived = collision.value();
            exorcisedPlayerInstances.erase(collision);
            archived.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
            exorcisedPlayerInstances.insert(archived.id, archived);
        }
    }
    return id;
}

CommandResult Service::handleTeamMenu(const QString &id, const QString &action) {
    if (action != "battle-assigned" && (!manager.instances.contains(id) || manager.instances[id].removing))
        return err("Este demônio não está mais disponível.");
    if (battle.active() || battle.busy())
        return err("Aguarde o fim da batalha ou das animações.");
    QStringList teams[2];
    for (auto it = assignedTeams.cbegin(); it != assignedTeams.cend(); ++it) {
        const auto unit = manager.instances.constFind(it.key());
        if (unit != manager.instances.cend() && !unit->removing && unit->stats.hp > 0)
            teams[it.value() - 1].append(it.key());
    }
    if (action == "battle-assigned") {
        QString error;
        if (teams[0].isEmpty() || teams[1].isEmpty())
            return err("Atribua pelo menos um demônio a cada time.");
        if (!startBattle(teams[0], teams[1], &error))
            return err(error);
    } else {
        const int team = action.back().digitValue();
        if (team < 0 || team > 2)
            return err("Time inválido.");
        if (manager.instances.value(id).species == "DemiFiend" && team != 1)
            return err("Demi-Fiend é o protagonista e deve permanecer no Time A.");
        if (team && !teams[team - 1].contains(id) && teams[team - 1].size() >= 4)
            return err("Esse time já tem quatro demônios.");
        if (team)
            assignedTeams[id] = team;
        else
            assignedTeams.remove(id);
    }
    syncWindows();
    return ok("Times atualizados.");
}

bool Service::beginHerobrineIntro(const QStringList &party, bool silent,
                                  bool minimize, QString *error) {
    const auto reject=[&](const QString &message) {
        if (error) *error=message;
        return false;
    };
    if (paused || demonsHidden || interactionPresentationActive() ||
        battle.busy() || creeperInteraction.anyCharging())
        return reject("O encontro não pode começar neste momento.");
    if (!catalog.find("Herobrine") ||
        config.values["herobrineSightings"].toInt()<5 ||
        config.values["bossUnlocks"].toArray().contains("Herobrine"))
        return reject("Herobrine ainda não está disponível.");
    if (party.isEmpty() || party.size()>4 || manager.instances.size()>=DemonManager::MaxActive)
        return reject("Equipe indisponível ou sem vaga para Herobrine.");
    QSet<QString> seen;
    for (const auto &id : party) {
        const auto unit=manager.instances.constFind(id);
        if (seen.contains(id) || unit==manager.instances.cend() ||
            unit->removing || unit->stats.hp<=0 || unit->animation.state()!="idle")
            return reject("Combatente indisponível.");
        seen.insert(id);
    }
    stopHerobrineAudio();
    if (!silent) {
        auto audio=std::make_unique<HerobrineBattleAudio>();
        if (!audio->start(dataPath()))
            return reject("Não foi possível iniciar a música do encontro.");
        herobrineAudio=std::move(audio);
    }
    herobrineIntroParty=party;
    herobrineIntroMinimize=minimize && !silent;
    herobrineIntroRevealing=false;
    herobrineIntroClock.start();
    logEvent("Herobrine: introdução iniciada.");
    return true;
}

void Service::stopHerobrineAudio() {
    if (herobrineAudio) {
        herobrineAudio->stop();
        herobrineAudio.reset();
    }
}

void Service::cancelHerobrineIntro() {
    herobrineIntroParty.clear();
    herobrineIntroRevealing=false;
    herobrineIntroMinimize=false;
    herobrineIntroClock.invalidate();
    stopHerobrineAudio();
}

QSet<quintptr> Service::herobrineProtectedWindows() const {
    // On the shared desktop the render producers are transparent. The
    // compositor is the real on-screen character window and must be protected
    // along with every other DSP-owned surface.
    QSet<quintptr> protectedWindows;
    for (auto *window : QApplication::topLevelWidgets())
        if (window && (window->isVisible() || window->isMinimized()))
            protectedWindows.insert(quintptr(window->winId()));
    return protectedWindows;
}

bool Service::advanceHerobrineIntro() {
    if (herobrineIntroParty.isEmpty()) return false;
    refreshSharedPresentation();
    // Use wall-clock time rather than the capped simulation timestep.
    // Keep the regular game paused without changing the user's pause flag.
    if (paused || demonsHidden || (herobrineAudio && herobrineAudio->failed())) {
        logEvent("Herobrine: introdução cancelada.");
        cancelHerobrineIntro();
        return true;
    }
    for (const auto &id : herobrineIntroParty) {
        const auto unit=manager.instances.constFind(id);
        auto *window=windows.value(id);
        if (unit==manager.instances.cend() || unit->removing || unit->stats.hp<=0 ||
            unit->animation.state()!="idle" || (window && window->isDragging())) {
            logEvent("Herobrine: combatente indisponível durante a introdução.");
            cancelHerobrineIntro();
            return true;
        }
    }
    if (manager.instances.size()>=DemonManager::MaxActive) {
        cancelHerobrineIntro();
        return true;
    }
    if (!herobrineIntroRevealing && herobrineIntroClock.elapsed()<5000) return true;
    if (herobrineIntroMinimize && !herobrineIntroRevealing) {
        // In natural encounters the allied overlays already exist.
        // Minimize applications, not the characters that must fight.
        if (config.values["allowDesktopActions"].toBool(true)) {
            // Hiding our own control panel avoids WM group minimization
            // of DSP's tool windows. The tray/menu still reopens the panel.
            const auto protectedWindows=herobrineProtectedWindows();
            if (panel && panel->isVisible()) panel->hide();
            if (!minimizeHerobrineWindows(protectedWindows))
                logEvent("Herobrine: não foi possível minimizar todas as janelas.");
        }
        refreshSharedPresentation();
        herobrineIntroRevealing=true;
        herobrineIntroClock.restart();
        return true;
    }
    if (herobrineIntroRevealing && herobrineIntroClock.elapsed()<200) return true;
    const auto party=herobrineIntroParty;
    herobrineIntroParty.clear();
    herobrineIntroRevealing=false;
    herobrineIntroMinimize=false;
    herobrineIntroClock.invalidate();
    QString error;
    if (!startBattle(party,{},&error,true)) {
        stopHerobrineAudio();
        logEvent("Herobrine: "+error);
        return true;
    }
    logEvent("Herobrine desafiou a equipe.");
    dirty=true;
    syncWindows();
    return true;
}

void Service::tickHerobrine(qint64 now) {
    if (!catalog.ids().contains("Herobrine") || now < nextHerobrineCheck)
        return;
    nextHerobrineCheck = now + 60000;
    if (demonsHidden || interactionPresentationActive() || battle.busy() ||
        config.values["bossUnlocks"].toArray().contains("Herobrine"))
        return;

    auto *rng = QRandomGenerator::global();
    const int sightings = config.values["herobrineSightings"].toInt();
    if (sightings >= 5) {
        if (rng->bounded(100) != 0)
            return;
        QStringList party;
        for (const auto &unit : manager.instances) {
            const auto *window = windows.value(unit.id);
            if (party.size() == 4)
                break;
            if (!unit.removing && unit.stats.hp > 0 && unit.age >= 1.6 &&
                unit.animation.state() == "idle" && window && window->isVisible() && !window->isDragging())
                party.append(unit.id);
        }
        if (!party.isEmpty()) {
            QString error;
            if (!beginHerobrineIntro(party,false,
                    config.values["allowDesktopActions"].toBool(true),&error))
                logEvent("Herobrine: "+error);
        }
        return;
    }
    if (rng->bounded(100) != 0)
        return;

    const auto screens = QGuiApplication::screens();
    if (screens.isEmpty())
        return;
    const QImage sprite(":/vfx/arena/herobrine-sighting.png");
    if (sprite.isNull())
        return;
    const auto area = screens.at(rng->bounded(int(screens.size())))->availableGeometry();
    auto *glimpse = new QLabel(nullptr, Qt::Tool | Qt::FramelessWindowHint |
        Qt::WindowStaysOnTopHint | Qt::WindowTransparentForInput | Qt::WindowDoesNotAcceptFocus);
    glimpse->setAttribute(Qt::WA_ShowWithoutActivating);
    glimpse->setAttribute(Qt::WA_TranslucentBackground);
    connect(this, &QObject::destroyed, glimpse, &QObject::deleteLater);
    glimpse->setPixmap(QPixmap::fromImage(sprite));
    glimpse->resize(sprite.size());
    glimpse->move(area.left() + rng->bounded(std::max(1, area.width() - sprite.width() + 1)),
                  area.top() + rng->bounded(std::max(1, area.height() - sprite.height() + 1)));
    glimpse->show();
    QTimer::singleShot(33, glimpse, [glimpse] {
        glimpse->hide();
        glimpse->deleteLater();
    });
    config.values["herobrineSightings"] = sightings + 1;
    dirty = true;
}

void Service::randomEncounter(qint64 now) {
    auto &random = *QRandomGenerator::global();
    if (paused || battle.active() || battle.busy() || creeperInteraction.anyCharging())
        return;
    QStringList group;
    for (const auto &demon : manager.instances) {
        const auto *window = windows.value(demon.id);
        if (demon.removing || demon.stats.hp <= 0)
            continue;
        if (demon.age < 1.6 || demon.animation.state() != "idle" || (window && window->isDragging()))
            return;
        group.append(demon.id);
    }
    // Determine boss eligibility before any random summon. A qualified
    // existing party must never acquire unrelated randomly generated allies
    // or opponents, even when the boss cannot currently be placed.
    const auto streaks = config.values["bossStreaks"].toObject();
    QStringList qualified;
    for (const auto &id : group)
        if (streaks.value(id).toInt() >= BossThreshold) qualified.append(id);
    const auto bosses = qualified.isEmpty() ? QStringList{} : nextBossTeam();
    if (!bosses.isEmpty()) {
        if (manager.instances.size() + bosses.size() > DemonManager::MaxActive ||
            !(itemEncounterRequested || randomSchedule.takeDue(now, random)))
            return;
        // Keep eligible members first, then fill the party only from
        // already-present living demons. No normal opponent is summoned.
        QStringList party = qualified.mid(0, 4);
        for (const auto &id : group) {
            if (party.size() >= 4) break;
            if (!party.contains(id)) party.append(id);
        }
        if (startBattle(party, {})) {
            if(itemEncounterRequested){randomSchedule.start(now);itemEncounterRequested=false;}
            dirty = true;
            logEvent("Random: encontro prioritário com chefe " + encounterBossSpecies);
        }
        return;
    }
    const int partySize = std::min(4, int(group.size()));
    const int opponentCapacity = std::min(4,
        std::max(0, manager.effectiveLimit() - int(manager.instances.size())));
    if (partySize == 0 || opponentCapacity == 0)
        return;
    int demiFiendLevel = 1;
    for (const auto &unit : manager.instances)
        if (unit.species == "DemiFiend" && !unit.removing && unit.stats.hp > 0) {
            demiFiendLevel = std::max(demiFiendLevel, unit.stats.level);
        }
    QStringList available;
    const auto unlockedBosses = config.values["bossUnlocks"].toArray();
    for (const auto &species : catalog.ids())
        if (species != "DemiFiend" &&
            (!bossSpecies.contains(species) || unlockedBosses.contains(species)))
            available.append(species);
    const int campaignStage = std::clamp(config.values.value("campaignStage").toInt(0), 0, 7);
    if (simulation::encounterSpecies(catalog, available, demiFiendLevel, campaignStage).isEmpty() ||
        !(itemEncounterRequested || randomSchedule.takeDue(now, random)))
        return;
    const int unlockedSpecies = unlockedDemonSpeciesCount();
    const int maximum = simulation::encounterGroupMaximum(unlockedSpecies, opponentCapacity);
    const int count = simulation::encounterGroupSize(unlockedSpecies, opponentCapacity,
        random.bounded(maximum));
    const auto selected = simulation::encounterParty(catalog, available, demiFiendLevel,
        count, [&random](quint32 upper) { return random.bounded(upper); }, campaignStage);
    if (selected.isEmpty()) return;
    QStringList opponents;
    for (const auto &species : selected) {
        const auto id = summonAtDefaultPosition(species, nullptr, true);
        if (id.isEmpty())
            break;
        opponents.append(id);
    }
    if (opponents.size() == selected.size() && startBattle(group.mid(0, partySize), opponents)) {
        if(itemEncounterRequested){randomSchedule.start(now);itemEncounterRequested=false;}
        dirty = true;
        logEvent(QString("Random: batalha automática, grupo %1 contra %2 demônios")
                     .arg(partySize).arg(opponents.size()));
        return;
    }
    for (const auto &id : opponents)
        manager.instances.remove(id);
}

void Service::chooseManualMove(const QString &id) {
    if (paused || battle.currentActor() != id || !battle.awaitingManual())
        return;
    const auto moves = battle.manualMoves();
    QStringList labels;
    for (const auto &name : moves.keys())
        labels << (name == "pass" ? QString("Passar a vez") : name == "physical" ? QString("Ataque básico") : name);
    bool accepted = false;
    const auto move = QInputDialog::getItem(nullptr, "Controle manual", "Movimento", labels, 0,
                                            false, &accepted);
    if (!accepted || paused || battle.currentActor() != id)
        return;
    const auto skill = moves.keys().value(labels.indexOf(move));
    if (skill.isEmpty())
        return;
    const auto targets = moves.value(skill);
    QStringList names;
    for (const auto &target : targets) {
        const auto unit = manager.instances.constFind(target);
        names << (unit == manager.instances.cend() ? QString("Aliado caído") :
                  catalog.find(unit->species)->name) + " · " + target;
    }
    const auto selection = skill == "pass" ? names.value(0) :
        QInputDialog::getItem(nullptr, "Controle manual", "Alvo", names, 0, false, &accepted);
    if (!accepted || paused || battle.currentActor() != id || !names.contains(selection))
        return;
    const auto result = battle.step(CombatChoice{skill, targets[names.indexOf(selection)]});
    if (!result.message.isEmpty()) {
        logEvent(result.message);
        if (auto *window = windows.value(id); window && skill != "pass")
            window->showMoveName(result.skill);
    }
}

namespace {
// Só os pixels da bola rebatível recebem cliques; o restante continua vazado.
class ProjectileInput final : public QWidget {
    InteractionManager &manager;
public:
    explicit ProjectileInput(InteractionManager &manager)
        : QWidget(nullptr, Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint |
                           Qt::WindowDoesNotAcceptFocus), manager(manager) {
        setAttribute(Qt::WA_TranslucentBackground);
        setAttribute(Qt::WA_ShowWithoutActivating);
    }
    void sync(const QRect &desktop) {
        QRegion hitboxes;
        for (const auto &shot : manager.projectiles)
            if (shot.reflectable && shot.remaining > 0.) {
                const auto center = shot.position.toPoint() - desktop.topLeft();
                hitboxes += QRect(center - QPoint(4, 4), QSize(9, 9));
            }
        if (hitboxes.isEmpty()) {
            hide();
            return;
        }
        if (geometry() != desktop)
            setGeometry(desktop);
        if (mask() != hitboxes)
            setMask(hitboxes);
        if (!isVisible())
            show();
        raise();
        update();
    }
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter painter(this);
        for (const auto &area : mask())
            painter.fillRect(area, QColor("#ff792b"));
    }
    void mousePressEvent(QMouseEvent *event) override {
        if (event->button() == Qt::LeftButton &&
            manager.reflectAt(event->globalPosition().toPoint())) {
            event->accept();
            return;
        }
        event->ignore();
    }
};

static void paintInteractionSprite(QPainter &painter, const InteractionSprite &sprite,
                                   QPointF center, double age, double remaining, int size = 0) {
    static const auto manifest = [] {
        QFile file(":/vfx/vfx_manifest.json");
        return InteractionEffectFrames(file.open(QIODevice::ReadOnly)
            ? QJsonDocument::fromJson(file.readAll()).object() : QJsonObject{});
    }();
    const auto frame = manifest.select(sprite, age, remaining);
    if (!frame)
        return;
    const QString &file = frame->file;
    const QString key = file + QLatin1Char(':') + QString::number(sprite.tint);
    // QCache's default cost is one per entry, which did not bound GPU-adjacent
    // CPU image memory when large effect frames or tint variants were loaded.
    // Costs are KiB, so the shared sprite cache is capped at roughly 32 MiB.
    static QCache<QString, QImage> cache(32 * 1024);
    const QImage *image = cache.object(key);
    QImage uncached;
    if (!image) {
        uncached = QImage(":/"+file).convertToFormat(QImage::Format_ARGB32);
        if (sprite.tint != 0xffffffffu) {
            const QColor tint = QColor::fromRgba(sprite.tint);
            for (int y = 0; y < uncached.height(); ++y) {
                auto *row = reinterpret_cast<QRgb *>(uncached.scanLine(y));
                for (int x = 0; x < uncached.width(); ++x) {
                    const QRgb p = row[x];
                    row[x] = qRgba(qRed(p)*tint.red()/255, qGreen(p)*tint.green()/255,
                                   qBlue(p)*tint.blue()/255, qAlpha(p)*tint.alpha()/255);
                }
            }
        }
        if (!uncached.isNull()) {
            const qsizetype kib = (uncached.sizeInBytes() + 1023) / 1024;
            if (kib > 0 && kib <= cache.maxCost()) {
                cache.insert(key, new QImage(uncached), int(kib));
                image = cache.object(key);
            }
        }
        // Oversized frames remain renderable without evicting the cache or
        // being retained indefinitely. Invalid files are not cached either.
        if (!image)
            image = &uncached;
    }
    if (image->isNull())
        return;
    painter.save();
    painter.setOpacity(sprite.opacity * (sprite.fade ? std::clamp(remaining * 4., 0., 1.) : 1.));
    painter.setCompositionMode(sprite.additive ? QPainter::CompositionMode_Plus : QPainter::CompositionMode_SourceOver);
    const bool smooth = frame->smooth;
    painter.setRenderHint(QPainter::SmoothPixmapTransform, smooth);
    const QSize dimensions = smooth && size > 0 ? image->size().scaled(size,size,Qt::KeepAspectRatio)
                                                  : image->size() * std::max(1,sprite.scale);
    painter.translate(center);
    painter.rotate(sprite.angle * age);
    painter.drawImage(QRectF(-dimensions.width()/2., -dimensions.height()/2., dimensions.width(), dimensions.height()), *image);
    painter.restore();
}

class InteractionOverlay final : public QWidget {
    const InteractionManager &manager;
public:
    explicit InteractionOverlay(const InteractionManager &manager)
        : QWidget(nullptr, Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint |
                           Qt::WindowTransparentForInput | Qt::WindowDoesNotAcceptFocus), manager(manager) {
        setAttribute(Qt::WA_TranslucentBackground);
        setAttribute(Qt::WA_ShowWithoutActivating);
    }
    void paintInto(QPainter &painter, QPoint origin) const {
        for (const auto &shot : manager.projectiles)
            if (shot.remaining > 0)
                nocturne::paintProjectile(painter, shot, shot.position.toPoint() - origin);
        for (const auto &particle : manager.particles) {
            if (particle.remaining <= 0) continue;
            const auto center=(particle.position + particle.visualOffset).toPoint() - origin;
            if (!particle.snapshot.isNull()) {
                painter.save();
                painter.setOpacity(.55 * std::clamp(particle.remaining / .25,0.,1.));
                painter.drawImage(center - QPoint(particle.snapshot.width()/2,particle.snapshot.height()/2),particle.snapshot);
                painter.restore();
            } else {
                nocturne::paintParticle(painter, particle, center);
            }
        }
    }
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter painter(this);
        paintInto(painter, pos());
    }
};
} // namespace

void Service::configureInteractions() {
    creeperInteraction.touchesCursor = [this](const QString &id, QPoint cursor) {
        const auto *window = windows.value(id);
        if (!window || !window->isVisible())
            return false;
        const QPoint local = window->mapFromGlobal(cursor);
        const QRect proximity(local - QPoint(10, 10), QSize(21, 21));
        const auto mask = window->visualShape().intersected(QRegion(window->rect()));
        if (!mask.isEmpty())
            return mask.intersects(proximity);
        const auto unit = manager.instances.constFind(id);
        const auto *species = unit == manager.instances.cend() ? nullptr : catalog.find(unit->species);
        return species && OverlayWidget::spawnBounds(species->viewportScale).intersects(proximity);
    };
    creeperInteraction.pose = [this](const QString &id, bool flash, float scale) {
        if (auto *window = windows.value(id)) {
            window->creeperFlash = flash;
            window->creeperScale = scale;
            window->update();
        }
    };
    creeperInteraction.explode = [this](const InteractionContext &ctx, const InteractionDemon &actor) {
        const int multiplier = actor.charged ? 2 : 1;
        const auto band = actor.body.adjusted(0, -10 * multiplier, 0, 10 * multiplier);
        for (const auto &victim : ctx.demons)
            if (victim.available && victim.id != actor.id && !victim.body.isEmpty() &&
                victim.body.bottom() >= band.top() && victim.body.top() <= band.bottom())
                ctx.applyEffect({InteractionEffect::Damage, victim.id, 100 * multiplier, 300 * multiplier, 0., {}, true});

        const auto intensity = config.values["interactionIntensity"].toString();
        const int particleCount = multiplier * (intensity == "low" ? 23 : intensity == "high" ? 69 : 46);
        for (int i = 0; i < particleCount; ++i) {
            const bool debris = i < 18;
            const double angle = ctx.randomInclusive(0, 6283) / 1000.;
            const double speed = ctx.randomInclusive(35, 105);
            interactions.spawnOriginal({debris ? InteractionParticle::Kind::Fragment : InteractionParticle::Kind::Smoke,
                                actor.body.center(), QPointF(std::cos(angle), std::sin(angle)) * speed,
                                .95, debris ? 0xffb9a373u : 0xffc7c3b3u});
        }
        reactionsAwaitingRemoval.append(actor.id);
        interactions.publish({InteractionEventType::Explosion, actor.id, {}});
        DesktopActions::requestMinimizeActiveWindow(config.values["allowDesktopActions"].toBool(true));
    };
    interactions.add(creeperInteraction);
    customInteractions.push_back(std::make_unique<ThorInteraction>(interactions));
    const auto configured = [this](const QString &species, ImmediateInteraction fallback) {
        const auto *definition = catalog.find(species);
        if (!definition || definition->externalInteraction.isEmpty()) return fallback;
        QString error;
        auto rule = parseExternalRule(QJsonDocument(definition->externalInteraction).toJson(), species, error);
        if (rule) return composeRule(interactions, std::move(*rule));
        qWarning() << "External rule fallback:" << species << error;
        return fallback;
    };
    customInteractions.push_back(std::make_unique<ImmediateInteraction>(configured("Snowman", snowmanInteraction(interactions))));
    customInteractions.push_back(std::make_unique<ImmediateInteraction>(endermanInteraction(interactions)));
    for (const QString &species : {QString("Pixie"), QString("HighPixie")}) {
        customInteractions.push_back(std::make_unique<ImmediateInteraction>(configured(species,
            pixieInteraction(interactions, species, species == "Pixie" ? 20 : 35))));
    }
    customInteractions.push_back(std::make_unique<MotionInteraction>(aliceInteraction(interactions)));
    customInteractions.push_back(std::make_unique<MotionInteraction>(ghastInteraction(interactions)));
    // Frost spells are battle-only; do not register autonomous desktop frost rules.
    customInteractions.push_back(std::make_unique<MotionInteraction>(bowserInteraction(interactions)));
    customInteractions.push_back(std::make_unique<MotionInteraction>(rescueInteraction(interactions)));
    customInteractions.push_back(std::make_unique<MotionInteraction>(slimeInteraction(interactions, "Slime")));
    customInteractions.push_back(std::make_unique<MotionInteraction>(slimeSplit(interactions, "Slime")));
    customInteractions.push_back(std::make_unique<MotionInteraction>(cacodemonInteraction(interactions)));
    customInteractions.push_back(std::make_unique<MotionInteraction>(masterHandInteraction(interactions)));
    customInteractions.push_back(std::make_unique<MotionInteraction>(ironGolemInteraction(interactions)));
    for (const auto &definition : customInteractions)
        interactions.add(*definition);
}

void Service::tickDesktopInteractions(qint64 now, double dt) {
    interactionDemons.clear();
    for (const auto &unit : std::as_const(manager.instances)) {
        auto *window = windows.value(unit.id);
        const auto *species = catalog.find(unit.species);
        if (!window || !species)
            continue;
        bool infected = false, held = false;
        window->swallowed = false;
        window->gripping = false;
        window->endermanHolding = false;
        window->carryMotionOwned=false;
        window->carriedBy.clear();
        window->heldHurt = false;
        window->outsideFrozen = false;
        const bool performing = !battle.active() && interactions.isActive(unit.id) && !window->isDragging();
        window->shotPoseLocked = performing && (unit.species == "Ghast" || unit.species == "Cacodemon");
        window->ghastMouthOpen &= performing && unit.species == "Ghast";
        const double time = now / 1000.;
        window->outsideTilt = performing && unit.species == "Alice" ? std::sin(time*8.)*6. : 0.;
        window->outsideLift = 0.;
        for (auto it = interactionStatuses.constFind(unit.id);
             it != interactionStatuses.cend() && it.key() == unit.id; ++it) {
            const auto type = it.value().type;
            const bool unexpired = it.value().expires > now;
            infected |= type == InteractionEffect::Infection && unexpired;
            held |= type == InteractionEffect::Carried || type == InteractionEffect::Swallowed;
            window->outsideFrozen |= type == InteractionEffect::Freeze && unexpired && !battle.active();
            window->swallowed |= type == InteractionEffect::Swallowed && unexpired &&
                                 !window->isDragging() && !battle.active();
        }
        if (window->property("_dspSharedProducer").toBool())
            window->setWindowOpacity(0.);
        else if (window->swallowed)
            window->setWindowOpacity(.12);
        else if (window->windowOpacity() < .99)
            window->setWindowOpacity(1.);
        interactionDemons.push_back({unit.id, unit.species, window->visualShape().boundingRect().translated(window->pos()),
                                         window->isDragging(), !held && !unit.removing && !pendingInteractionDamage.contains(unit.id) &&
                                         unit.stats.hp > 0 && unit.age >= 1.6,
                                         species->model.startsWith("models/Doom/"),
                                         unit.stats.hp <= unit.maxHp(*species) / 2, infected, unit.chargedCreeper, held, window->facesRight()});
        interactionDemons.back().effectOffset = dsp::visualEffectOffset(species->visual);
        interactionDemons.back().animation = unit.animation.state();
        interactionDemons.back().animationRevision = unit.animation.revision();
        if (species->id == "Ghast")
            if (const auto mouth = window->ghastMouth())
                interactionDemons.back().mouth = window->mapToGlobal(*mouth);
        if (species->id == "Cacodemon" && unit.animation.state() == "attack")
            if (const auto mouth = window->cacoMouth())
                interactionDemons.back().mouth = window->mapToGlobal(*mouth);
    }
    interactionMonitors.clear();
    interactionWorkAreas.clear();
    for (const auto *screen : QGuiApplication::screens()) {
        interactionMonitors.push_back(screen->geometry());
        interactionWorkAreas.push_back(screen->availableGeometry());
    }
    const auto cursor = QCursor::pos();
    const double distance = (cursor - interactionCursor).manhattanLength();
    interactionIdle = distance == 0 ? interactionIdle + dt : 0;
    interactionCursor = cursor;
    InteractionContext context{interactionDemons, interactionMonitors, interactionWorkAreas, cursor,
                               dt > 0 ? distance / dt : 0, interactionIdle, DesktopActions::foregroundWindow(),
                               {}, [](int lo, int hi) { return QRandomGenerator::global()->bounded(lo, hi + 1); }, {}};
    if (interactionPresentationActive() || demonsHidden) {
        interactionStatuses.clear();
        interactionFallen.clear();
    }
    infectionImmunity.removeIf([this, now](auto it) {
        return it.value() <= now || !manager.instances.contains(it.key());
    });
    interactionStatuses.removeIf([this, now](auto it) {
        if ((it.value().type == InteractionEffect::Carried || it.value().type == InteractionEffect::Swallowed) &&
            windows.value(it.key()) && windows.value(it.key())->isDragging())
            return true;
        if (it.value().type == InteractionEffect::Infection && it.value().expires <= now &&
            manager.instances.contains(it.key()))
            infectionImmunity.insert(it.key(), now + 9000);
        const bool waitingForLanding = it.value().type == InteractionEffect::Carried &&
            it.value().variant.startsWith("enderman:");
        return (!waitingForLanding && it.value().expires <= now) || !manager.instances.contains(it.key());
    });
    interactionFallen.removeIf([now](auto it) { return it.value().expires <= now; });
    fallenView.clear();
    for (auto it = interactionFallen.cbegin(); it != interactionFallen.cend(); ++it)
        fallenView.push_back({it.key(), it->species, it->center});
    context.fallen = fallenView;
    context.applyEffect = [this, &context, now](const EffectRequest &effect) {
        dispatchInteractionEffect(effect, context, now, logEvent);
    };
    const auto intensity = config.values["interactionIntensity"].toString();
    context.intensity = intensity == "low" ? .5 : intensity == "high" ? 1.5 : 1.;
    interactions.tick(context, dt, !demonsHidden,
                      interactionPresentationActive(), config.values["interactionLimit"].toInt(3),
                      [](const QString &) { return true; });
    interactionStatuses.removeIf([this, now, dt](auto it) {
        if (it.value().type != InteractionEffect::Carried ||
            !it.value().variant.startsWith("enderman:"))
            return false;
        const auto carrierId = it.value().variant.mid(9);
        auto *carrier = windows.value(carrierId);
        auto *passenger = windows.value(it.key());
        auto actor = manager.instances.find(carrierId);
        auto target = manager.instances.find(it.key());
        if (!carrier || !passenger || actor == manager.instances.end() ||
            target == manager.instances.end() || actor->removing || target->removing ||
            actor->stats.hp <= 0 || target->stats.hp <= 0 || carrier->isDragging() ||
            passenger->isDragging())
            return true;
        const QRect body = carrier->logicalAnatomicalBounds();
        if (!body.isValid()) return true;
        carrier->carryMotionOwned=true;
        passenger->carryMotionOwned=true;
        if (it.value().expires <= now) {
            const auto *screen = QGuiApplication::screenAt(actor->position + body.center());
            if (!screen)
                screen = QGuiApplication::primaryScreen();
            if (!screen)
                return true;
            const int ground = screen->geometry().bottom() - carrier->logicalVitalsFoot() - VitalsPanelDepth;
            if (carrier->logicalVitalsFoot()<0) return true;
            constexpr double descentPixelsPerSecond = 520.;
            actor->position.setY(std::min(ground, actor->position.y() +
                std::max(1, qRound(descentPixelsPerSecond * dt))));
            if (actor->position.y() == ground) {
                actor->pet = {}; target->pet = {};
                carrier->carryMotionOwned=false; passenger->carryMotionOwned=false;
                passenger->heldHurt=false;
                carrier->endermanHolding=false;
                return true;
            }
        }
        const QRect passengerBody=passenger->logicalAnatomicalBounds();
        if (!passengerBody.isValid()) return false;
        const QPointF grip=carrier->logicalGrip().value_or(QPointF(body.center().x() + (carrier->facesRight()?1:-1)*body.width()*.35,body.top()+body.height()*.65));
        target->position=actor->position+dsp::carryAttachment(grip,body,passengerBody,carrier->facesRight());
        carrier->endermanHolding = true;
        passenger->heldHurt = true;
        passenger->carriedBy=carrier;
        if (!passenger->property("_dspSharedProducer").toBool()) passenger->raise();
        return false;
    });
    for (auto it = interactionStatuses.cbegin(); it != interactionStatuses.cend(); ++it) {
        if (it.value().type != InteractionEffect::Carried || it.value().expires <= now ||
            !interactions.isActive(it.value().variant))
            continue;
        if (auto *hand = windows.value(it.value().variant)) {
            hand->gripping = true;
            hand->raise();
        }
    }
    for (const auto &target : context.demons) {
        if (!target.available || target.dragging || target.species == "Slime")
            continue;
        bool recentlySlowed = false;
        for (auto it = interactionStatuses.constFind(target.id);
             it != interactionStatuses.cend() && it.key() == target.id; ++it)
            recentlySlowed |= it.value().type == InteractionEffect::Slow && it.value().expires > now + 1750;
        if (recentlySlowed)
            continue;
        const QPoint feet(target.body.center().x(),target.body.bottom());
        for (const auto &particle : interactions.particles) {
            if (particle.kind != InteractionParticle::Kind::SlimePool || particle.remaining <= 0)
                continue;
            const QPoint gap = feet-particle.position.toPoint();
            if (std::abs(gap.x()) <= particle.size && std::abs(gap.y()) <= 5) {
                context.applyEffect({InteractionEffect::Slow,target.id,0,0,2.});
                break;
            }
        }
    }
    for (const auto &actor : std::as_const(reactionsAwaitingRemoval)) {
        const auto unit = manager.instances.constFind(actor);
        if (unit != manager.instances.cend()) {
            FallenDemon fallen{unit->species, unit->position, now + 8000, {}, *unit};
            interactionFallen.insert(actor, std::move(fallen));
        }
        if (auto *window = windows.value(actor))
            window->hide();
        manager.instances.remove(actor);
        dirty = true;
    }
    reactionsAwaitingRemoval.clear();
    const bool hasParticles = std::any_of(interactions.particles.begin(), interactions.particles.end(),
                                         [](const auto &particle) { return particle.remaining > 0; });
    const bool hasProjectiles = std::any_of(interactions.projectiles.begin(), interactions.projectiles.end(),
                                          [](const auto &shot) { return shot.remaining > 0; });
    if (hasParticles || hasProjectiles) {
        if (!interactionOverlay)
            interactionOverlay = std::make_unique<InteractionOverlay>(interactions);
        QRect desktop;
        for (const auto &area : interactionMonitors)
            desktop = desktop.united(area);
        if (interactionOverlay->geometry() != desktop)
            interactionOverlay->setGeometry(desktop);
        if (sharedSurface) {
            interactionOverlay->hide();
            auto *overlay=static_cast<InteractionOverlay *>(interactionOverlay.get());
            QRegion area;
            for (const auto &shot : interactions.projectiles) if (shot.remaining>0) {
                const auto center=shot.position.toPoint()-desktop.topLeft();
                area|=QRect(center-QPoint(160,160),QSize(320,320));
            }
            for (const auto &particle : interactions.particles) if (particle.remaining>0) {
                const auto center=(particle.position+particle.visualOffset).toPoint()-desktop.topLeft();
                const int extent=std::max({160,particle.size+32,particle.snapshot.width(),particle.snapshot.height()});
                area|=QRect(center-QPoint(extent,extent),QSize(2*extent,2*extent));
            }
            sharedSurface->setExternalPainter([overlay](QPainter &painter,QPoint origin) {
                overlay->paintInto(painter,origin);
            },area);
        } else {
            if (!interactionOverlay->isVisible()) interactionOverlay->show();
            interactionOverlay->update();
        }
        if (hasProjectiles && !projectileInput)
            projectileInput = std::make_unique<ProjectileInput>(interactions);
        if (projectileInput)
            static_cast<ProjectileInput *>(projectileInput.get())->sync(desktop);
    } else {
        if (sharedSurface) sharedSurface->setExternalPainter({});
        if (interactionOverlay)
            interactionOverlay->hide();
        if (projectileInput)
            projectileInput->hide();
    }
}
CommandResult Service::searchInBrowser(const QString &question) {
    if (question.trimmed().isEmpty())
        return err("Digite uma pergunta ou termos de pesquisa.");
    QUrl url("https://duckduckgo.com/");
    QUrlQuery query;
    query.addQueryItem("q", question.trimmed());
    url.setQuery(query);
    return QDesktopServices::openUrl(url) ? ok("Pesquisa aberta no navegador padrão")
                                          : err("Não foi possível abrir o navegador padrão");
}
CommandResult Service::execute(const QStringList &a) {
    if (a.isEmpty())
        return err("Comando vazio. Use help.");
    const auto cmd = a[0].toLower();
    auto arg = [&](int i) { return a.value(i); };
    auto arity = [&](int low, int high) { return a.size() >= low && a.size() <= high; };
    QString error;
    if (!herobrineIntroParty.isEmpty() && cmd=="battle" && arity(2,2) &&
        (arg(1)=="stop" || arg(1)=="cancel")) {
        cancelHerobrineIntro();
        return ok("Introdução do Herobrine cancelada.");
    }
    if (!battle.postBattlePending().isEmpty() &&
        (cmd == "mode" || cmd == "ask" || cmd == "search" || cmd == "battle-team" ||
         (cmd == "battle" && arg(1) != "status") ||
         (battle.postBattlePending().contains(arg(1)) &&
          QStringList{"animate", "attack", "hurt", "victory", "idle", "exorcise"}.contains(cmd))))
        return err("Aguarde o level up terminar");
    if(cmd=="item") {
        if(arity(2,2) && arg(1)=="list") return ok(itemCatalog.ids().join('\n'));
        if(arity(2,2) && arg(1)=="pending") {
            QStringList lines;
            for(auto it=pendingItems.cbegin();it!=pendingItems.cend();++it)
                for(const auto &item:it.value()) lines<<it.key()+" | "+item.name;
            return ok(lines.join('\n'));
        }
        if(arity(3,4) && arg(1)=="drop") {
            std::optional<int> x;
            if(a.size()==4){bool valid=false;int v=arg(3).toInt(&valid);if(!valid)return err("Invalid screen x");x=v;}
            return dropItem(arg(2),x)?ok("Item dropped: "+arg(2)):err("Item unavailable or drop blocked");
        }
        return err("Use item list | item drop ID [x] | item pending");
    }
    if (cmd == "wander") {
        if (arity(2, 2) && arg(1) == "status") {
            const bool global = config.values["wander"].toBool(true);
            QStringList lines{QString("Wander: %1 | Pausa global: %2")
                .arg(global ? "on" : "off", wanderBlocked() ? "sim" : "não")};
            const QStringList states{"resting", "walking", "falling", "paused"};
            for (const auto &unit : manager.instances) {
                const auto *definition = catalog.find(unit.species);
                lines << QString("%1 | %2 | %3 | %4 | %5 | %6 px/s")
                    .arg(unit.id, unit.species, definition->airborne ? "airborne" : "ground",
                         states[unit.pet.phase], global && unit.wander ? "on" : "off")
                    .arg(std::hypot(unit.pet.velocity.x(), unit.pet.velocity.y()), 0, 'f', 1);
            }
            return ok(lines.join('\n'));
        }
        const auto option = a.last().toLower();
        if (!arity(2, 3) || (option != "on" && option != "off"))
            return err("Use wander on|off|status ou wander ID on|off");
        const bool enabled = option == "on";
        if (a.size() == 2) {
            if (!config.set("wander", enabled, &error))
                return err(error);
        } else {
            if (!manager.instances.contains(arg(1)))
                return err("Instância desconhecida: " + arg(1));
            auto &unit = manager.instances[arg(1)];
            unit.wander = enabled;
            if (enabled)
                unit.manuallyPlaced = false;
        }
        dirty = true;
        return save(&error) ? ok("Passeio atualizado") : err(error);
    }
    if (cmd == "panel" && arity(1, 1)) {
        showPanel();
        return ok("Painel do DSP aberto.");
    }
    if (cmd == "help")
        return ok(
            "DSP — Demon Summoning Program\nhelp | panel | list | list-active | info [ESPÉCIE/ID]\nsummon "
            "ESPÉCIE [1..8] | summon-random [1..8] | summon-group ESPÉCIE... [vs ESPÉCIE...]\nrevive ID | exorcise ID | "
            "attack ID | hurt ID | victory ID | idle ID\nanimate ID NOME [VELOCIDADE] [loop]\nmove "
            "ID X Y | mode normal|hit|exorcise|celebrate|command|battle|move\nbattle-team ID [ID…] vs ID [ID…] | "
            "battle ID ID [auto] | battle status|stop|cancel | random status | wander on|off|status | wander ID on|off\nfavorites "
            "[add|remove ESPÉCIE] | config [set CHAVE VALOR_JSON]\nask PERGUNTA | search TERMOS | "
            "timer SEGUNDOS [TEXTO]\nremind SEGUNDOS/ISO8601 TEXTO | reminders | note add TEXTO | "
            "notes\nfiles DIRETÓRIO TERMO | open CAMINHO | status | quit\nAs aspas agrupam "
            "argumentos no prompt; quit encerra também o renderizador. Ctrl+D fecha apenas o "
            "prompt.");
    if (cmd == "list" && arity(1, 1))
        {
        QJsonArray visible;
        for (const auto &id : availableSpecies())
            visible.append(catalog.find(id)->json());
        return ok(json(visible));
    }
    if (cmd == "list-active" && arity(1, 1))
        return ok(json(manager.json()));
    if (cmd == "revive" && arity(2, 2)) {
        if (manager.instances.contains(arg(1)) && manager.instances.value(arg(1)).species == "DemiFiend")
            return err("A morte do Demi-Fiend restaura o último checkpoint; ele não pode ser revivido isoladamente.");
        if (!manager.instances.contains(arg(1)) && exorcisedPlayerInstances.contains(arg(1))) {
            auto &unit = exorcisedPlayerInstances[arg(1)];
            if (unit.stats.hp > 0) return err("Este demônio já está vivo.");
            const auto *definition = catalog.find(unit.species);
            if (!definition) return err("Definição do demônio indisponível.");
            const int oldMp = unit.stats.mp;
            unit.stats = unit.effectiveStats(*definition);
            unit.stats.mp = std::clamp(oldMp, 0, unit.stats.mp);
            unit.revivalPending = true;
        } else if (!manager.revive(arg(1), 1.0, &error)) return err(error);
        dirty = true;
        syncWindows();
        return save(&error) ? ok("Demônio revivido: " + arg(1)) : err(error);
    }
    if (cmd == "info" && arity(1, 2)) {
        if (a.size() == 1)
            {
        QJsonArray visible;
        for (const auto &id : availableSpecies())
            visible.append(catalog.find(id)->json());
        return ok(json(visible));
    }
        if (const auto *s = catalog.find(arg(1)); s && availableSpecies().contains(s->id))
            return ok(json(s->json()));
        if (manager.instances.contains(arg(1)))
            return ok(json(manager.instances[arg(1)].json()));
        return err("Demônio/instância desconhecido");
    }
    if (cmd == "random") {
        if (!arity(1, 2) || (a.size() == 2 && arg(1) != "status"))
            return err("Use random status. Os encontros aleatórios ficam sempre ativos.");
        const auto next = randomSchedule.nextAt();
        const auto seconds = std::max(0LL, (next - simulationTime() + 999) / 1000);
        return ok(QString("Modo random ativo. Próximo sorteio em %1 min %2 s")
                      .arg(seconds / 60).arg(seconds % 60));
    }
    if (cmd == "summon" || cmd == "summon-random" || cmd == "summon-group") {
        QStringList species;
        int count = 1;
        qsizetype groupSplit = 0;
        bool good = true;
        if (cmd == "summon-group") {
            if (a.size() < 2)
                return err("summon-group ESPÉCIE... [vs ESPÉCIE...]");
            const auto separator = a.indexOf("vs", 1);
            if (separator >= 0) {
                if (separator < 2 || separator >= a.size() - 1 || a.indexOf("vs", separator + 1) >= 0)
                    return err("summon-group ESPÉCIE... vs ESPÉCIE...");
                groupSplit = separator - 1;
            }
            species = a.mid(1);
            if (groupSplit)
                species.removeAt(groupSplit);
        } else {
            const bool random = cmd == "summon-random";
            if (!arity(random ? 1 : 2, random ? 2 : 3))
                return err("summon ESPÉCIE [QUANTIDADE] / summon-random [QUANTIDADE]");
            if (a.size() > (random ? 1 : 2))
                count = arg(random ? 1 : 2).toInt(&good);
            if (!good || count < 1 || count > DemonManager::MaxActive)
                return err("Quantidade: 1 a 8");
            const auto pool = availableSpecies();
            if (random && pool.isEmpty())
                return err("Nenhuma espécie disponível no catálogo.");
            for (int i = 0; i < count; ++i)
                species << (random ? pool.at(QRandomGenerator::global()->bounded(int(pool.size())))
                                   : arg(1));
        }
        if (manager.instances.size() + species.size() > manager.effectiveLimit())
            return err("Limite de demônios atingido; nenhum foi criado");
        if (species.contains("DemiFiend") && !protagonistInstanceId().isEmpty())
            return err("Demi-Fiend já está invocado como protagonista.");
        for (const auto &s : species)
            if (const auto *definition = catalog.find(s); !definition || !availableSpecies().contains(definition->id))
                return err("Espécie indisponível: " + s);
        QStringList ids;
        for (const auto &s : species) {
            const auto id = summonAtDefaultPosition(s, &error);
            if (id.isEmpty()) {
                for (const auto &created : ids)
                    manager.instances.remove(created);
                return err(error);
            }
            ids << id;
        }
        if (groupSplit)
            arrangeTeams(ids.mid(0, groupSplit), ids.mid(groupSplit));
        dirty = true;
        syncWindows();
        return ok("Invocado(s):\n" + ids.join('\n'));
    }
    if (cmd == "exorcise" || cmd == "attack" || cmd == "hurt" || cmd == "victory" ||
        cmd == "idle") {
        if (!arity(2, 2))
            return err(cmd + " ID");
        if (cmd == "exorcise" && manager.instances.contains(arg(1)) &&
            manager.instances.value(arg(1)).species == "DemiFiend")
            return err("Demi-Fiend só pode deixar a equipe pela derrota e retorno ao checkpoint.");
        if (battle.busy())
            return err("Aguarde o fim das animações");
        if (battle.active())
            return err("Aguarde o fim do combate automático");
        if (!manager.play(arg(1), cmd, &error))
            return err(error);
        if (cmd == "exorcise") {
            auto unit = manager.instances.value(arg(1));
            if (unit.playerOwned && unit.species != "DemiFiend") {
                unit.removing = false;
                unit.exorciseAfterHurt = false;
                exorcisedPlayerInstances.insert(unit.id, unit);
            }
            assignedTeams.remove(arg(1));
        }
        dirty = true;
        syncWindows();
        return ok(cmd + ": " + arg(1));
    }
    if (cmd == "animate") {
        if (!arity(3, 5) || !manager.instances.contains(arg(1)))
            return err("animate ID NOME [VELOCIDADE] [loop]");
        auto &d = manager.instances[arg(1)];
        if (arg(2) == "exorcise" && d.species == "DemiFiend")
            return err("Demi-Fiend só pode deixar a equipe pela derrota e retorno ao checkpoint.");
        if (d.removing || battle.active() || battle.busy())
            return err("Instância ocupada");
        bool valid = true;
        double speed = a.size() > 3 ? arg(3).toDouble(&valid) : 1;
        if (!valid || (a.size() == 5 && arg(4) != "loop") ||
            !d.animation.play(arg(2), catalog.find(d.species)->animations, true, speed,
                              a.size() == 5, catalog.find(d.species)->clipDurations.value(arg(2))))
            return err("Animação, velocidade ou loop inválido");
        if (arg(2) == "exorcise") {
            d.animation.play("exorcise", catalog.find(d.species)->animations, true, speed, false,
                             catalog.find(d.species)->clipDurations.value("exorcise"));
            d.removing = true;
        }
        dirty = true;
        return ok("Animação iniciada");
    }
    if (cmd == "move") {
        if (!arity(4, 4) || !manager.instances.contains(arg(1)))
            return err("move ID X Y");
        bool x, y;
        auto p = QPoint(arg(2).toInt(&x), arg(3).toInt(&y));
        if (!x || !y)
            return err("Coordenadas inteiras obrigatórias");
        const auto viewportScale = catalog.find(manager.instances[arg(1)].species)->viewportScale;
        const auto position = OverlayWidget::constrainPosition(p, nullptr, viewportScale);
        manager.instances[arg(1)].position = position;
        manager.instances[arg(1)].pet.cooldown = 2.;
        dirty = true;
        syncWindows();
        return ok("Posição atualizada dentro da área de trabalho");
    }
    if (cmd == "mode") {
        if (!arity(2, 2) ||
            !QStringList{"normal", "hit", "exorcise", "celebrate", "command", "battle", "move"}
                 .contains(arg(1)))
            return err("Modo inválido (use help)");
        mode = arg(1);
        selected.clear();
        syncWindows();
        return ok("Modo: " + mode);
    }
    if (cmd == "crash" && arity(2, 2) && arg(1) == "show") {
        if (!catalog.ids().contains("Crash")) return err("Espécie indisponível: Crash");
        auto prefs = config.values["crash"].toObject();
        prefs["hidden"] = false;
        config.values["crash"] = prefs;
        dirty = true;
        syncWindows();
        return ok("Crash visível");
    }
    if (cmd == "battle" && arg(1) == "status" && arity(2, 2))
        return ok(QString("Ativa: %1 | Ação: %2 | Ator: %3 | Inteiros: %4 | Piscando: %5 | Resultado: %6")
                      .arg(battle.active()).arg(battle.turn()).arg(battle.currentActor())
                      .arg(battle.fullIcons()).arg(battle.halfIcons()).arg(battle.result()));
    if (cmd == "battle" && arg(1) == "cancel" && arity(2, 2)) {
        if (!battle.active())
            return err("Nenhuma batalha ativa.");
        battle.cancel();
        stopHerobrineAudio();
        config.values["bossStreaks"] = QJsonObject{};
        for (const auto &id : temporaryBossIds())
            manager.play(id, "exorcise");
        dirty = true;
        for (auto &unit : manager.instances) {
            unit.stats.hp = 0;
            if (!unit.removing)
                manager.play(unit.id, "exorcise");
        }
        lastBattleReport = "Batalha cancelada. Todos os demônios ativos foram derrotados.";
        if (panel)
            panel->findChild<QPlainTextEdit *>("latestBattle")->setPlainText(lastBattleReport);
        logEvent(lastBattleReport);
        if (paused)
            setPaused(false);
        dirty = true;
        syncWindows();
        if (desktopArena)
            desktopArena->fadeOut();
        return ok(lastBattleReport);
    }
    if (cmd == "battle" && arg(1) == "stop" && arity(2, 2)) {
        if (!battle.active() && battle.busy())
            return err("Aguarde o fim das animações");
        battle.cancel();
        stopHerobrineAudio();
        config.values["bossStreaks"] = QJsonObject{};
        for (const auto &id : temporaryBossIds())
            manager.play(id, "exorcise");
        dirty = true;
        // Window creation and GL initialization may block the GUI thread.
        // Start the fade clock only after this synchronous work completes.
        syncWindows();
        if (desktopArena)
            desktopArena->fadeOut();
        return ok("Batalha encerrada");
    }
    if (cmd == "battle" || cmd == "battle-team") {
        QStringList teamA, teamB;
        if (cmd == "battle-team") {
            const auto separator = a.indexOf("vs", 1);
            if (separator < 2 || separator >= a.size() - 1)
                return err("battle-team ID [ID…] vs ID [ID…]");
            teamA = a.mid(1, separator - 1);
            teamB = a.mid(separator + 1);
        } else {
            if (!arity(3, 4) || (a.size() == 4 && arg(3) != "auto") || arg(1) == "step")
                return err("Combate automático. Use battle-team ID [ID…] vs ID [ID…]");
            teamA = {arg(1)};
            teamB = {arg(2)};
        }
        if (!startBattle(teamA, teamB, &error))
            return err(error);
        syncWindows();
        return ok("Batalha automática iniciada");
    }
    if (cmd == "favorites") {
        auto fav = config.values["favorites"].toArray();
        if (arity(1, 1))
            return ok(json(fav));
        if (!arity(3, 3) || (arg(1) != "add" && arg(1) != "remove"))
            return err("favorites [add|remove ESPÉCIE]");
        const auto *s = catalog.find(arg(2));
        if (!s)
            return err("Espécie desconhecida");
        if (arg(1) == "add" && !fav.contains(s->id))
            fav << s->id;
        else if (arg(1) == "remove")
            for (int i = fav.size() - 1; i >= 0; --i)
                if (fav[i] == s->id)
                    fav.removeAt(i);
        config.values["favorites"] = fav;
        dirty = true;
        return save(&error) ? ok("Favoritos salvos") : err(error);
    }
    if (cmd == "config") {
        if (arity(1, 1))
            return ok(json(config.values));
        if (!arity(4, 4) || arg(1) != "set")
            return err("config set CHAVE VALOR_JSON");
        QJsonParseError pe;
        auto doc = QJsonDocument::fromJson(("[" + arg(3) + "]").toUtf8(), &pe);
        if (pe.error || doc.array().size() != 1)
            return err("Valor JSON inválido; strings precisam de aspas JSON");
        if (QStringList{"instances", "reminders", "notes", "favorites", "bossUnlocks", "bossStreaks", "bossWins",
                        "commonEnemyUnlocks", "legacyCommonEnemyUnlocks", "checkpoint", "checkpointBoss",
                        "campaignStage", "assignedTeams", "starterPixieGranted", "herobrineSightings"}.contains(arg(2)))
            return err("Use o comando específico para esses dados");
        if (arg(2) == "limit" && doc.array()[0].toInt() < manager.instances.size())
            return err("Limite menor que a quantidade ativa");
        if (arg(2) == "shortcuts") {
            auto shortcuts = doc.array()[0].toObject();
            QStringList used;
            for (auto it = shortcuts.begin(); it != shortcuts.end(); ++it) {
                auto sequence =
                    QKeySequence::fromString(it.value().toString(), QKeySequence::PortableText);
                if (!QStringList{"normal", "hit", "exorcise", "celebrate", "command", "battle",
                                 "move"}
                         .contains(it.key()) ||
                    !it.value().isString() || sequence.isEmpty() ||
                    used.contains(sequence.toString()))
                    return err("Atalhos inválidos ou duplicados");
                used << sequence.toString();
            }
        }
        if (!config.set(arg(2), doc.array()[0], &error))
            return err(error);
        if (arg(2) == "shortcuts")
            for (auto *w : windows)
                configureShortcuts(w);
        manager.limit = config.values["limit"].toInt();
        dirty = true;
        return save(&error) ? ok("Configuração salva") : err(error);
    }
    if (cmd == "search" || cmd == "ask")
        return searchInBrowser(a.mid(1).join(' '));
    if (cmd == "timer" || cmd == "remind") {
        if (a.size() < 2 || (cmd == "remind" && a.size() < 3))
            return err(cmd + " SEGUNDOS TEXTO (remind também aceita ISO8601)");
        bool valid;
        double secs = arg(1).toDouble(&valid);
        qint64 due = 0;
        auto now = QDateTime::currentMSecsSinceEpoch();
        if (valid && std::isfinite(secs) && secs > 0 && secs <= 31536000)
            due = now + qint64(secs * 1000);
        else if (!valid && cmd == "remind")
            due = QDateTime::fromString(arg(1), Qt::ISODate).toMSecsSinceEpoch();
        if (due <= now || due > now + 31536000000LL)
            return err("Data/duração inválida (até 1 ano; ISO8601 inclui fuso)");
        auto array = config.values["reminders"].toArray();
        if (array.size() >= 100)
            return err("Limite de 100 lembretes");
        auto id = QUuid::createUuid().toString(QUuid::WithoutBraces);
        array << QJsonObject{
            {"id", id},
            {"due", double(due)},
            {"text", a.size() > 2 ? a.mid(2).join(' ') : "Hee-ho! Temporizador concluído."}};
        config.values["reminders"] = array;
        dirty = true;
        return save(&error) ? ok("Lembrete salvo: " + id) : err(error);
    }
    if (cmd == "reminders" && arity(1, 1))
        return ok(json(config.values["reminders"]));
    if (cmd == "note" && a.size() > 2 && arg(1) == "add") {
        auto notes = config.values["notes"].toArray();
        notes << QJsonObject{{"text", a.mid(2).join(' ')},
                             {"created", QDateTime::currentDateTimeUtc().toString(Qt::ISODate)}};
        config.values["notes"] = notes;
        dirty = true;
        return save(&error) ? ok("Anotação salva") : err(error);
    }
    if (cmd == "notes" && arity(1, 1))
        return ok(json(config.values["notes"]));
    if (cmd == "files" && arity(3, 3)) {
        QFileInfo dir(arg(1));
        if (!dir.isDir() || !dir.isReadable())
            return err("Diretório inacessível");
        QStringList matches;
        QDirIterator it(dir.absoluteFilePath(), QDir::Files | QDir::Readable | QDir::NoSymLinks,
                        QDirIterator::Subdirectories);
        int scanned = 0;
        QElapsedTimer budget;
        budget.start();
        while (it.hasNext() && scanned < 10000 && matches.size() < 100 && budget.elapsed() < 500) {
            auto path = it.next();
            ++scanned;
            if (QFileInfo(path).fileName().contains(arg(2), Qt::CaseInsensitive))
                matches << path;
        }
        return ok(
            matches.join('\n') +
            "\n(busca limitada a 100 resultados, 10.000 arquivos e 500 ms; sem links simbólicos)");
    }
    if (cmd == "open" && arity(2, 2)) {
        QFileInfo f(arg(1));
        if (!f.exists() || !f.isReadable() || f.isExecutable() || !f.isFile())
            return err("Escolha um arquivo de documento acessível e não executável");
        const QStringList suffixes = {"txt",  "md",   "pdf", "png",  "jpg",  "jpeg",
                                      "gif",  "webp", "csv", "json", "html", "odt",
                                      "docx", "xlsx", "ods", "mp3",  "wav",  "mp4"};
        if (!suffixes.contains(f.suffix().toLower()))
            return err("Tipo de arquivo não permitido para abertura");
        return QDesktopServices::openUrl(QUrl::fromLocalFile(f.absoluteFilePath()))
                   ? ok("Arquivo aberto no aplicativo padrão")
                   : err("Não foi possível abrir arquivo");
    }
    if (cmd == "status" && arity(1, 1)) {
        QStorageInfo disk(dataPath());
        return ok(QString("DSP · %1 · CPU: %2\nInstâncias: %3/%4 · modo: %5\nDados: %6\nDisco "
                          "disponível: %7 MiB\nRAM/uso de CPU: indisponível nesta "
                          "implementação\nPerguntas: pesquisa no navegador\nAtalhos globais: "
                          "indisponíveis; terminal e "
                          "Alt+1..7 na janela\nÁudio: indisponível (volume reservado)")
                      .arg(QSysInfo::prettyProductName(), QSysInfo::currentCpuArchitecture())
                      .arg(manager.instances.size())
                      .arg(manager.limit)
                      .arg(mode, dataPath())
                      .arg(disk.bytesAvailable() / 1048576) +
                  QString("\nInterações: %1 · limite: %2")
                      .arg(paused ? "pausadas" : demonsHidden ? "ocultas" :
                           interactionPresentationActive() ? "aguardando fim do combate/relatório" : "ativas")
                      .arg(config.values["interactionLimit"].toInt(3)));
    }
    if (cmd == "quit" && arity(1, 1)) {
        cancelHerobrineIntro();
        if (!save(&error))
            return err(error);
        qInfo("DSP_SHUTDOWN quit accepted");
        // DesktopArena rejects ordinary close events on ALL platforms.
        // QApplication::quit() can therefore be vetoed on X11 as well.
        // Save has succeeded; leave time for the local reply to be delivered.
        logEvent("DSP_SHUTDOWN quit accepted");
        QTimer::singleShot(100, this, [this] {
            qInfo("DSP_SHUTDOWN quit timer fired");
            logEvent("DSP_SHUTDOWN quit timer fired");
            desktopArena.reset();
            qInfo("DSP_SHUTDOWN arena released");
            logEvent("DSP_SHUTDOWN arena released");
            QCoreApplication::exit(0);
        });
        return ok("DSP encerrando");
    }
    return err("Comando ou argumentos inválidos: " + cmd + ". Use help.");
}
} // namespace dsp
