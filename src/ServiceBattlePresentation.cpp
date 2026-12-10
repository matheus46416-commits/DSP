#include "Service.h"
#include <QApplication>
#include <QScreen>
#include <QLabel>
#include <QPainter>
#include <QPixmap>
#include <QGuiApplication>
#include <algorithm>

namespace dsp {
void Service::syncBattleEffects(qint64 now) {
    constexpr qint64 fade = 400, hold = 1400;
    for (auto it = reportUntil.begin(); it != reportUntil.end();) {
        if (now < it.value()) {
            ++it;
            continue;
        }
        if (auto *window = windows.value(it.key())) {
            window->battleReport.clear();
            window->setUnlockNotice({});
            window->setLevelEffect(0, false, false);
        }
        battle.completeLevelUp(it.key());
        it = reportUntil.erase(it);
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
    bool fits = true;
    for (int team = 0; team < 2 && fits; ++team) {
        const int left = team == 0 ? area.left() : area.center().x() + 1;
        const int right = team == 0 ? area.center().x() : area.right();
        spawnZone = QRect(QPoint(left, area.top() + 36), QPoint(right, area.bottom()));
        const auto &members = team == 0 ? first : second;
        for (qsizetype i = 0; i < members.size(); ++i) {
            auto &unit = manager.instances[members[i]];
            const auto *definition = catalog.find(unit.species);
            const auto footprint = OverlayWidget::spawnBounds(definition->viewportScale);
            const QPoint preferred(left + spawnZone->width() * (1 + 2 * (i % 2)) / 4 - footprint.center().x(),
                                   area.bottom() - 16 - footprint.bottom() - int(i / 2) * footprint.height());
            const auto free = manager.findSpawnPosition(*definition, preferred);
            if (!free) {
                fits = false;
                break;
            }
            unit.position = *free;
        }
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
            static const QPixmap icons[] = {QPixmap(":/vfx/sprites/press-turn-red.png"),
                                            QPixmap(":/vfx/sprites/press-turn-blue.png")};
            for (int i = 0; i < 4; ++i) {
                const int x = 10 + (team == 0 ? i : 3 - i) * 32;
                const bool lit = i < half ? blink : i < half + full;
                painter.setOpacity(lit ? 1. : .25);
                painter.drawPixmap(QRect(x, 1, 17, 28), icons[team]);
            }
            painter.end();
            label->setPixmap(image);
        }
        label->move(team == 0 ? area.left() + 12 : area.right() - label->width() - 11, area.top() + 8);
        label->show();
    }
}

} // namespace dsp
