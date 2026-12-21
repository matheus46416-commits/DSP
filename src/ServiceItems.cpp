#include "Service.h"
#include "DesktopGround.h"
#include <QApplication>
#include <QScreen>
#include <QPainter>
#include <QRandomGenerator>
#include <QFileInfo>
#include <QTimer>
#include <QElapsedTimer>
#include <cmath>

namespace dsp {
/* DSP_ITEMS_UPDATE_V1 */
namespace {
constexpr double kItemLandSeconds = 12.;
constexpr double kItemFadeSeconds = 1.;
constexpr double kItemSpawnInterval = 300.;

class ItemImageWindow final : public QWidget {
    QList<QImage> frames;
    int frameIndex = 0;
    QTimer animationTimer;
    QElapsedTimer animationClock;
    bool landed = false;
    qreal opacity_ = 1.;
public:
    void setLanded(bool value) { if (landed != value) { landed = value; update(); } }
    void setItemOpacity(qreal value) {
        value = std::clamp(value, 0., 1.);
        if (!qFuzzyCompare(opacity_, value)) { opacity_ = value; update(); }
    }
    explicit ItemImageWindow(QList<QImage> value, int size)
        : QWidget(nullptr, Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint |
                               Qt::WindowTransparentForInput | Qt::WindowDoesNotAcceptFocus),
          frames(trimItemFrameMargins(std::move(value))) {
        setAttribute(Qt::WA_TranslucentBackground);
        setAttribute(Qt::WA_ShowWithoutActivating);
        setFixedSize(size, size);
        animationClock.start();
        animationTimer.setInterval(frames.size() > 1 ? 140 : 33);
        connect(&animationTimer, &QTimer::timeout, this, [this] {
            if (frames.size() > 1) frameIndex = (frameIndex + 1) % frames.size();
            update();
        });
        animationTimer.start();
    }
    void paintEvent(QPaintEvent *) override {
        if (frames.isEmpty()) return;
        QPainter p(this);
        // Pixel-art pickups: no interpolation on 2D item sprites.
        p.setRenderHint(QPainter::SmoothPixmapTransform, false);
        p.setOpacity(opacity_);
        const QImage &image = frames.at(frameIndex);
        const qreal phase = animationClock.elapsed() / 1000.0;
        const qreal pulse = 0.94 + 0.06 * (0.5 + 0.5 * std::sin(phase * 2.4));
        const int bob = qRound(std::sin(phase * 2.8));
        QRect target = itemImageTargetRect(image.size(), size(), landed ? 1. : pulse, landed ? 0 : bob);
        if (landed) target.moveBottom(height() - 1);
        p.drawImage(target, image);
    }
};
} // namespace

bool Service::dropItem(const QString &id, std::optional<int> x) {
    const auto *d = itemCatalog.find(id);
    if (!d || fallingItems.size() >= 3 || demonsHidden || paused || interactionPresentationActive())
        return false;
    auto *screen = QGuiApplication::primaryScreen();
    if (x)
        for (auto *candidate : QGuiApplication::screens())
            if (*x >= candidate->availableGeometry().left() && *x <= candidate->availableGeometry().right()) {
                screen = candidate;
                break;
            }
    if (!screen) return false;
    const QRect area = desktopGroundArea(screen->availableGeometry(), screen->geometry());
    if (area.width() < d->size || area.height() < d->size) return false;
    auto item = std::make_unique<DesktopItem>();
    item->definition = *d;
    item->area = area;
    item->fall.size = d->size;
    item->fall.position = QPointF(
        x ? std::clamp(*x - d->size / 2, area.left(), area.right() - d->size + 1)
          : QRandomGenerator::global()->bounded(area.left(), area.right() - d->size + 2),
        area.top() - d->size);
    if (d->model.isEmpty())
        item->window = std::make_unique<ItemImageWindow>(d->frames, d->size);
    else {
        auto model = std::make_unique<OverlayWidget>();
        model->setWindowFlag(Qt::WindowTransparentForInput, true);
        model->setWindowFlag(Qt::WindowDoesNotAcceptFocus, true);
        model->setModelPath(d->model, true, 0, 0, {}, 0, 1, {}, 1, d->size);
        model->setEffects(false);
        model->setProperty("previewTimeMs", 2400);
        model->setAnimation("idle", 0.);
        item->model = model.get();
        item->window = std::move(model);
    }
    item->window->move(item->fall.position.toPoint());
    item->window->show();
    fallingItems.push_back(std::move(item));
    return true;
}

void Service::applyItem(const QString &id, const PendingItem &item) {
    auto unit = manager.instances.find(id);
    if (unit == manager.instances.end() || unit->removing || unit->stats.hp <= 0) return;
    const auto *species = catalog.find(unit->species);
    if (!species) return;
    if (item.effect.kind == "condition") {
        if (!battle.active() || !battle.participated(id)) {
            pendingItems[id].append(item);
            return;
        }
        const auto targets =
            battle.applyItemCondition(id, item.effect.condition, item.effect.target, item.effect.turns);
        for (const auto &target : targets) {
            if (auto *w = windows.value(target)) {
                w->setCombatStatus(item.effect.condition);
                w->showMoveName(item.name);
            }
        }
        logEvent(QString("Item %1: %2 -> %3").arg(item.name, item.effect.condition, targets.join(", ")));
        return;
    }
    if (item.effect.kind == "scale") {
        itemScales[id] = {item.effect.scale, simulationTime() + 1000LL * item.effect.durationSeconds};
        if (auto *w = windows.value(id)) w->showMoveName(item.name);
        return;
    }
    if (item.effect.kind == "stage") {
        if (!battle.applyItemStage(id, item.effect.stat, item.effect.stages, item.effect.personal))
            pendingItems[id].append(item);
        else if (auto *w = windows.value(id))
            w->showMoveName(item.name);
        return;
    }
    if (item.effect.kind == "encounter") {
        itemEncounterRequested = true;
        randomSchedule.start(simulationTime());
        return;
    }
    // Resource heal / damage (percent or absolute amount).
    auto healOne = [&](const QString &targetId) {
        auto targetUnit = manager.instances.find(targetId);
        if (targetUnit == manager.instances.end() || targetUnit->removing || targetUnit->stats.hp <= 0)
            return;
        const auto *targetSpecies = catalog.find(targetUnit->species);
        if (!targetSpecies) return;
        auto &value = item.effect.resource == "hp" ? targetUnit->stats.hp : targetUnit->stats.mp;
        const int before = value;
        const int maximum =
            item.effect.resource == "hp" ? targetUnit->maxHp(*targetSpecies) : targetUnit->maxMp(*targetSpecies);
        // Absolute / percent heals never revive (hp already must be > 0) and never exceed max.
        value = item.effect.apply(value, maximum);
        if (auto *w = windows.value(targetId)) {
            w->showBattleEffect(value >= before ? "heal" : "physical");
            w->showMoveName(item.name);
        }
        dirty = true;
        logEvent(QString("Item %1: %2 %3 -> %4").arg(item.name, targetId).arg(before).arg(value));
    };

    if (item.effect.target == "allies") {
        // Team membership: prefer active battle team; otherwise assignedTeams menu grouping.
        QStringList recipients;
        if (battle.active() && battle.participated(id)) {
            const int team = battle.displayTeam(id);  // 1-based
            for (const auto &unitIt : manager.instances) {
                if (battle.displayTeam(unitIt.id) == team && unitIt.stats.hp > 0 && !unitIt.removing)
                    recipients.append(unitIt.id);
            }
        } else {
            const int team = assignedTeams.value(id, 0);
            if (team != 0) {
                for (auto it = assignedTeams.cbegin(); it != assignedTeams.cend(); ++it)
                    if (it.value() == team) {
                        const auto unitIt = manager.instances.constFind(it.key());
                        if (unitIt != manager.instances.cend() && unitIt->stats.hp > 0 && !unitIt->removing)
                            recipients.append(it.key());
                    }
            }
            if (recipients.isEmpty())
                recipients.append(id);  // no team assigned: heal only the collector
        }
        for (const auto &rid : recipients)
            healOne(rid);
        return;
    }
    healOne(id);
}

void Service::applyOpeningItems(const QStringList &participants) {
    for (const auto &id : participants)
        for (const auto &item : takeBattleItems(pendingItems, id))
            applyItem(id, item);
}

void Service::tickItems(double dt) {
    for (auto it = itemScales.begin(); it != itemScales.end();)
        if (!manager.instances.contains(it.key()) || it.value().second <= simulationTime())
            it = itemScales.erase(it);
        else
            ++it;
    for (auto it = pendingItems.begin(); it != pendingItems.end();)
        if (!manager.instances.contains(it.key()))
            it = pendingItems.erase(it);
        else
            ++it;
    if (demonsHidden || interactionPresentationActive()) {
        for (auto &item : fallingItems)
            item->window->hide();
        return;
    }
    const auto ids = itemCatalog.ids();
    if (!ids.isEmpty() && qEnvironmentVariableIntValue("DSP_BENCHMARK_CONTROLLED") != 1 &&
        qEnvironmentVariableIntValue("DSP_ITEMS_DISABLED") != 1 && !manager.instances.isEmpty()) {
        itemCountdown -= dt;
        if (itemCountdown <= 0.) {
            // Fresh probability in [0.40, 0.60] every attempt; timer always restarts.
            const double chance = 0.40 + QRandomGenerator::global()->generateDouble() * 0.20;
            if (QRandomGenerator::global()->generateDouble() < chance)
                dropItem(ids.at(QRandomGenerator::global()->bounded(int(ids.size()))));
            itemCountdown = kItemSpawnInterval;
        }
    }
    for (auto it = fallingItems.begin(); it != fallingItems.end();) {
        auto &item = **it;
        const auto swept = item.fall.advance(dt, itemLandingLine(item.area));
        QString recipient;
        double first = 1.e30;
        for (const auto &unit : manager.instances) {
            auto *w = windows.value(unit.id);
            if (!w || !w->isVisible() || !w->summonFinished() || unit.removing || unit.stats.hp <= 0 ||
                w->swallowed)
                continue;
            const QPoint corrected = w->sharedFrameOrigin() - w->sharedRawFrameOrigin();
            const QRegion body = w->itemCollisionRegion().translated(unit.position + corrected);
            if (!body.isEmpty() && itemTouchesBody(swept, body) && body.boundingRect().top() < first) {
                recipient = unit.id;
                first = body.boundingRect().top();
            }
        }
        if (!recipient.isEmpty()) {
            const PendingItem effect{item.definition.name, item.definition.effect};
            if (effect.effect.nextBattle) {
                pendingItems[recipient].append(effect);
                if (auto *w = windows.value(recipient))
                    w->showMoveName(effect.name + " - NEXT BATTLE");
                logEvent(QString("Item %1 reservado para a próxima batalha de %2")
                             .arg(effect.name, recipient));
            } else
                applyItem(recipient, effect);
            it = fallingItems.erase(it);
            continue;
        }
        // Natural despawn: stay kItemLandSeconds, then fade for kItemFadeSeconds, then remove.
        if (item.fall.landedAge >= kItemLandSeconds + kItemFadeSeconds) {
            it = fallingItems.erase(it);
            continue;
        }
        if (item.model) {
            const auto body = item.model->logicalVisualBounds();
            const QPoint pos =
                item.fall.bounds().center().toPoint() - (body.isValid() ? body.center() : QPoint());
            item.model->setDesktopPosition(pos);
            if (item.fall.landedAge >= kItemLandSeconds) {
                const qreal t =
                    std::clamp((item.fall.landedAge - kItemLandSeconds) / kItemFadeSeconds, 0., 1.);
                item.window->setWindowOpacity(1. - t);
            }
        } else {
            auto *img = static_cast<ItemImageWindow *>(item.window.get());
            img->setLanded(item.fall.landedAge > 0.);
            if (item.fall.landedAge >= kItemLandSeconds) {
                const qreal t =
                    std::clamp((item.fall.landedAge - kItemLandSeconds) / kItemFadeSeconds, 0., 1.);
                img->setItemOpacity(1. - t);
            }
            item.window->move(item.fall.position.toPoint());
        }
        if (!item.window->isVisible()) item.window->show();
        ++it;
    }
    if (itemEncounterRequested) randomEncounter(simulationTime());
}
} // namespace dsp
