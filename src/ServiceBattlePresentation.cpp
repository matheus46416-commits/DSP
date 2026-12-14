#include "Service.h"
#include <QApplication>
#include <QScreen>
#include <QLabel>
#include <QPainter>
#include <QPixmap>
#include <QImage>
#include <QGuiApplication>
#include <algorithm>

namespace dsp {
void Service::syncBattleEffects(qint64 now) {
    constexpr qint64 fade = 400, hold = 1400;
    // The first expired report ends the entire presentation, including
    // survivors whose victory or unlock presentation started later.
    const bool expired = std::any_of(reportUntil.cbegin(), reportUntil.cend(),
        [now](qint64 deadline) { return now >= deadline; });
    if (expired) {
        auto pending = battle.postBattlePending();
        for (auto it = reportUntil.cbegin(); it != reportUntil.cend(); ++it)
            pending.insert(it.key());
        for (const auto &id : pending) {
            if (auto *window = windows.value(id)) {
                window->battleReport.clear();
                window->setUnlockNotice({});
                window->setLevelEffect(0, false, false);
            }
            battle.completeLevelUp(id);
        }
        reportUntil.clear();
        levelEffectStarts.clear();
    }
    for (const auto &id : QStringList(battle.postBattlePending().values())) {
        auto *window = windows.value(id);
        if (!window) {
            battle.completeLevelUp(id);
            continue;
        }
        if (reportUntil.contains(id) || !battle.victoryFinished(id))
            continue;
        if (!levelEffectStarts.contains(id))
            levelEffectStarts[id] = now;
        const auto elapsed = now - levelEffectStarts.value(id);
        const bool promoted = battle.levelUpPending().contains(id);
        const auto learned = battle.learnedSkills.value(id);
        const qint64 noticeElapsed = elapsed - fade - (promoted ? hold : 0);
        const qint64 noticeDuration = learned.isEmpty() ? 0 : UnlockNoticeDurationMs;
        if (noticeElapsed >= 0 && noticeElapsed < noticeDuration) {
            // One notice contains every newly learned skill and stays visible for 5s.
            window->setUnlockNotice(QString("Desbloqueou: %1").arg(learned.join(", ")));
            window->setLevelEffect(.73F, false, true);
        } else if (noticeElapsed >= noticeDuration) {
            window->setUnlockNotice({});
            const auto report = battle.reports.value(id);
            window->battleReport = QString("Dano causado: %1\nDano recebido: %2\nHP curado: %3\nRessurreições: %4\nÍcones convertidos: %5\nÍcones gastos: %6")
                .arg(report.damage).arg(report.received).arg(report.healing)
                .arg(report.revives).arg(report.gained).arg(report.spent);
            window->setLevelEffect(.73F, false, true);
            reportUntil[id] = now + 20000;
        } else {
            window->setUnlockNotice({});
            const auto opacity = std::clamp(elapsed / double(fade), 0., 1.);
            window->setLevelEffect(float(.73 * opacity), promoted && elapsed >= fade, true);
        }
    }
    for (auto it = levelEffectStarts.begin(); it != levelEffectStarts.end();) {
        if (!battle.postBattlePending().contains(it.key())) {
            if (auto *window = windows.value(it.key())) window->setUnlockNotice({});
            it = levelEffectStarts.erase(it);
        } else
            ++it;
    }
    const auto center = battle.drawReady();
    if (!center)
        return;
    const auto *screen = QGuiApplication::screenAt(*center);
    if (!screen)
        screen = QGuiApplication::primaryScreen();
    constexpr qint64 fadeIn = 300, visible = 1500, fadeOut = 400;
    if (!screen || (drawOverlay && (drawOverlay->screen() != screen ||
                                     now - drawStarted >= fadeIn + visible + fadeOut))) {
        drawOverlay.reset();
        battle.completeDraw();
        return;
    }
    const auto area = screen->availableGeometry();
    if (!drawOverlay) {
        if (area.width() < 136 || area.height() < 40) {
            battle.completeDraw();
            return;
        }
        drawOverlay = std::make_unique<QLabel>(nullptr, Qt::Tool | Qt::FramelessWindowHint |
            Qt::WindowStaysOnTopHint | Qt::WindowTransparentForInput | Qt::WindowDoesNotAcceptFocus);
        drawOverlay->setAttribute(Qt::WA_TranslucentBackground);
        drawOverlay->setAttribute(Qt::WA_ShowWithoutActivating);
        drawOverlay->setScreen(const_cast<QScreen *>(screen));
        drawOverlay->setFixedSize(136, 40);
        drawOverlay->move(std::clamp(center->x() - 68, area.left(), area.right() - 135),
                          std::clamp(center->y() - 20, area.top(), area.bottom() - 39));
        drawStarted = now;
    }
    const auto elapsed = now - drawStarted;
    QPixmap image(drawOverlay->size());
    image.fill(Qt::transparent);
    QPainter painter(&image);
    painter.setOpacity(std::clamp(std::min(elapsed / double(fadeIn),
        (fadeIn + visible + fadeOut - elapsed) / double(fadeOut)), 0., 1.));
    OverlayWidget::paintEffectText(painter, "EMPATE", image.rect(), Qt::white);
    painter.end();
    static_cast<QLabel *>(drawOverlay.get())->setPixmap(image);
    if (!demonsHidden)
        drawOverlay->show();
}

bool Service::interactionPresentationActive() const {
    return !herobrineIntroParty.isEmpty() || battle.active() || !battle.postBattlePending().isEmpty() ||
           !reportUntil.isEmpty() || battle.drawPresentationPending();
}

void Service::arrangeTeams(const QStringList &first, const QStringList &second) {
    const auto *screen = QGuiApplication::primaryScreen();
    if (!screen)
        return;
    const QRect area = screen->availableGeometry();
    QMap<QString, QPoint> original;
    for (const auto &id : first + second) {
        original[id] = manager.instances[id].position;
        manager.instances[id].position = {-100000, -100000};
    }
    // First try a shared baseline. Pack the two teams consecutively across
    // the available width, preserving team order. Use the same conservative
    // footprints as ordinary spawning, not the transparent window canvases.
    const QRect usable = area.adjusted(0, 36, 0, -16);
    const QStringList members = first + second;
    QList<QRect> footprints;
    int totalWidth = 0, maxHeight = 0;
    for (const auto &id : members) {
        const auto *definition = catalog.find(manager.instances[id].species);
        const auto box = OverlayWidget::spawnBounds(definition->viewportScale);
        footprints.append(box);
        totalWidth += box.width();
        maxHeight = std::max(maxHeight, box.height());
    }
    QList<QRect> obstacles;
    for (const auto &unit : manager.instances) {
        if (original.contains(unit.id)) continue;
        if (const auto *definition = catalog.find(unit.species))
            obstacles.append(OverlayWidget::spawnBounds(definition->viewportScale).translated(unit.position));
    }
    const auto clear = [&](const QRect &box, const QList<QRect> &occupied) {
        return usable.contains(box) && std::none_of(occupied.cbegin(), occupied.cend(),
            [&](const QRect &other) { return other.intersects(box); });
    };
    bool fits = false;
    if (totalWidth <= usable.width() && maxHeight <= usable.height()) {
        QList<int> baselines{usable.bottom()};
        for (const auto &obstacle : obstacles)
            baselines.append(obstacle.top() - 1);
        std::sort(baselines.begin(), baselines.end(), std::greater<int>());
        for (int baseline : baselines) {
            if (baseline - maxHeight + 1 < usable.top() || baseline > usable.bottom()) continue;
            // Greedy left-to-right placement is complete for a fixed baseline:
            // every occupied interval is skipped before placing the next box.
            QList<QPoint> positions;
            int x = usable.left();
            for (const auto &box : footprints) {
                QRect candidate(QPoint(x, baseline - box.height() + 1), box.size());
                bool moved;
                do {
                    moved = false;
                    for (const auto &obstacle : obstacles) {
                        if (candidate.intersects(obstacle)) {
                            candidate.moveLeft(obstacle.right() + 1);
                            moved = true;
                        }
                    }
                } while (moved);
                if (!clear(candidate, obstacles)) break;
                positions.append(candidate.topLeft() - box.topLeft());
                x = candidate.right() + 1;
            }
            if (positions.size() != members.size()) continue;
            // Spread the line evenly when the whole horizontal band is free.
            if (obstacles.isEmpty()) {
                const int spare = usable.width() - totalWidth;
                for (qsizetype i = 0; i < positions.size(); ++i)
                    positions[i].rx() += int((i + 1) * qint64(spare) / (positions.size() + 1));
            }
            for (qsizetype i = 0; i < members.size(); ++i)
                manager.instances[members[i]].position = positions[i];
            fits = true;
            break;
        }
    }
    // If a line cannot fit, search for a non-overlapping packing on the
    // whole screen. Try larger rectangles first and backtrack over edge
    // candidates instead of restoring the initial overlapping positions
    // merely because a fixed two-column layout failed.
    if (!fits && maxHeight <= usable.height()) {
        QList<int> order;
        for (int i = 0; i < footprints.size(); ++i) order.append(i);
        std::stable_sort(order.begin(), order.end(), [&](int a, int b) {
            return qint64(footprints[a].width()) * footprints[a].height() >
                   qint64(footprints[b].width()) * footprints[b].height();
        });
        QList<QRect> occupied = obstacles;
        QMap<int, QPoint> positions;
        // At most eight combatants. Bound the search to keep the UI responsive.
        int budget = 100000;
        const auto pack = [&](auto &&self, int depth) -> bool {
            if (depth == order.size()) return true;
            if (--budget < 0) return false;
            const int i = order[depth];
            const QRect box = footprints[i];
            QList<int> xs{usable.left(), usable.right() - box.width() + 1};
            QList<int> ys{usable.bottom() - box.height() + 1, usable.top()};
            for (const auto &other : occupied) {
                xs << other.right() + 1 << other.left() - box.width();
                ys << other.top() - box.height() << other.bottom() + 1;
            }
            std::sort(xs.begin(), xs.end());
            xs.erase(std::unique(xs.begin(), xs.end()), xs.end());
            std::sort(ys.begin(), ys.end(), std::greater<int>());
            ys.erase(std::unique(ys.begin(), ys.end()), ys.end());
            if (i >= first.size()) std::reverse(xs.begin(), xs.end());
            for (int y : ys) for (int x : xs) {
                const QRect candidate(QPoint(x,y), box.size());
                if (!clear(candidate, occupied)) continue;
                occupied.append(candidate);
                positions[i] = candidate.topLeft() - box.topLeft();
                if (self(self, depth + 1)) return true;
                occupied.removeLast();
                positions.remove(i);
                if (budget < 0) return false;
            }
            return false;
        };
        fits = pack(pack, 0);
        if (fits)
            for (int i = 0; i < members.size(); ++i)
                manager.instances[members[i]].position = positions.value(i);
    }
    // Insufficient room: retain an on-screen best-effort arrangement rather
    // than returning all fighters to their original stacked coordinates.
    if (!fits) {
        for (qsizetype i = 0; i < members.size(); ++i) {
            const auto box = footprints[i];
            const int x = usable.left() + (members.size() > 1 ?
                int(i * qint64(std::max(0, usable.width() - box.width())) / (members.size() - 1)) : 0);
            const int y = std::max(usable.top(), usable.bottom() - box.height() + 1);
            manager.instances[members[i]].position = QPoint(x,y) - box.topLeft();
        }
        fits = true;
    }
    spawnZone.reset();
    if (!fits)
        for (auto it = original.cbegin(); it != original.cend(); ++it)
            manager.instances[it.key()].position = it.value();
    else {
        for (const auto &id : first + second)
            manager.instances[id].manuallyPlaced = false;
        dirty = true;
    }
}

void Service::syncTurnHud() {
    const auto *screen = QGuiApplication::primaryScreen();
    for (int team = 0; team < 2; ++team) {
        auto &widget = turnHud[team];
        if (demonsHidden || !battle.active() || !screen) {
            if (widget)
                widget->hide();
            continue;
        }
        if (!widget) {
            widget = std::make_unique<QLabel>(nullptr, Qt::Tool | Qt::FramelessWindowHint |
                Qt::WindowStaysOnTopHint | Qt::WindowTransparentForInput | Qt::WindowDoesNotAcceptFocus);
            widget->setAttribute(Qt::WA_TranslucentBackground);
            widget->setAttribute(Qt::WA_ShowWithoutActivating);
            widget->setFixedSize(134, 30);
        }
        const auto area = screen->availableGeometry();
        auto *label = static_cast<QLabel *>(widget.get());
        const bool active = battle.activeTeam() == team;
        const int half = active ? battle.halfIcons() : 0;
        const int full = active ? battle.fullIcons() : 0;
        const bool blink = half > 0 && (clock.elapsed() / 330) % 2 == 0;
        const int state = half + 5 * full + 25 * blink;
        if (!label->property("turnIconState").isValid() ||
            label->property("turnIconState").toInt() != state) {
            label->setProperty("turnIconState", state);
            QPixmap image(label->size());
            image.fill(Qt::transparent);
            QPainter painter(&image);
            painter.setRenderHint(QPainter::Antialiasing);
            painter.setPen(Qt::NoPen);
            painter.setBrush(QColor(17, 19, 23, 220));
            painter.drawRoundedRect(image.rect(), 9, 9);
            // Keep only CPU-side images in static storage. QPixmap may use
            // platform resources and must not outlive QApplication on Windows.
            static const QImage icons[] = {QImage(":/vfx/sprites/press-turn-red.png"),
                                          QImage(":/vfx/sprites/press-turn-blue.png")};
            for (int i = 0; i < 4; ++i) {
                const int x = 10 + (team == 0 ? i : 3 - i) * 32;
                const bool lit = i < half ? blink : i < half + full;
                painter.setOpacity(lit ? 1. : .25);
                painter.drawImage(QRect(x, 1, 17, 28), icons[team]);
            }
            painter.end();
            label->setPixmap(image);
        }
        label->move(team == 0 ? area.left() + 12 : area.right() - label->width() - 11, area.top() + 8);
        label->show();
    }
}

} // namespace dsp
