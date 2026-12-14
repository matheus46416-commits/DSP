#include "Service.h"
#include "SimulationPolicies.h"
#include "DesktopArena.h"
#include <QDialog>
#include <QPlainTextEdit>
#include <QDateTime>
#include <algorithm>

namespace dsp {
const QStringList Service::bossSpecies{"Thor", "EnderDragon", "MasterHand", "Cyberdemon",
    "SpiderMastermind", "Mewtwo", "Herobrine"};
bool Service::startBattle(const QStringList &first, const QStringList &second, QString *error, bool herobrine) {
    if (paused || creeperInteraction.anyCharging()) {
        if (error)
            *error = paused ? "Retome a simulação antes de batalhar." : "Aguarde a explosão do Creeper.";
        return false;
    }
    if (!herobrineIntroParty.isEmpty() || battle.active() || battle.busy()) {
        if (error)
            *error = "Já existe uma batalha ou apresentação em andamento.";
        return false;
    }
    const auto unlocked = config.values["bossUnlocks"].toArray();
    const auto streaks = config.values["bossStreaks"].toObject();
    const auto qualified = [&](const QStringList &team) {
        return std::any_of(team.begin(), team.end(), [&](const QString &id) {
            return streaks.value(id).toInt() >= 20;
        });
    };
    QStringList party = first, enemies = second;
    QString bossName, bossId;
    if (!herobrine && (qualified(first) || qualified(second))) {
        for (const auto &id : bossSpecies)
            if (id != "Herobrine" && catalog.ids().contains(id) && !unlocked.contains(id)) {
                bossName = id;
                break;
            }
    }
    if (herobrine) {
        if (!catalog.ids().contains("Herobrine") || config.values["herobrineSightings"].toInt() < 5 || unlocked.contains("Herobrine")) {
            if (error)
                *error = "Herobrine ainda não está disponível.";
            return false;
        }
        bossName = "Herobrine";
    } else if (!qualified(first) && qualified(second)) {
        party = second;
    }
    if (!bossName.isEmpty()) {
        const auto *definition = catalog.find(bossName);
        if (!definition)
            return false;
        // A temporary boss may exceed a user-selected lower cap, never the hard cap.
        if (manager.instances.size() >= DemonManager::MaxActive) {
            if (error) *error = "Limite de 8 personagens: libere uma vaga para o chefe.";
            return false;
        }
        const int limit = manager.limit;
        const auto placement = manager.findSpawnPosition;
        manager.limit = std::max(limit, int(manager.instances.size()) + 1);
        manager.findSpawnPosition = {};
        bossId = manager.summon(bossName, QPoint{}, error);
        manager.limit = limit;
        manager.findSpawnPosition = placement;
        if (bossId.isEmpty())
            return false;
        auto &boss = manager.instances[bossId];
        int level = definition->stats.level;
        for (int unlock : definition->unlockLevels)
            level = std::max(level, unlock);
        boss.levelsGained = level - definition->stats.level;
        boss.stats = boss.effectiveStats(*definition);
        boss.tactic = "attack";
        enemies = {bossId};
    } else {
        party = first;
    }
    if (!battle.start(party, enemies, error, !demonsHidden, !bossId.isEmpty())) {
        if (!bossId.isEmpty())
            manager.instances.remove(bossId);
        return false;
    }
    encounterBossId = bossId;
    encounterBossSpecies = bossName;
    encounterFirst = party;
    encounterSecond = enemies;
    for(auto &item:fallingItems) item->window->hide();
    applyOpeningItems(party+enemies);
    for (int team : {0, 1})
        if (battle.hasSnowWard(team))
            logEvent(QString("Manto de Neve: time %1 recebeu resistência a Gelo.").arg(team == 0 ? "A" : "B"));
    desktopArena.reset();
    if (!bossId.isEmpty() || config.values["desktopArena"].toBool(true)) {
        if (const auto *definition=arenaCatalog.select(bossName,unlockedArenaBosses())) {
            auto arena=std::make_unique<DesktopArena>(*definition);
            if (arena->attach())
                desktopArena=std::move(arena);
            else
                logEvent("Arena indisponível nesta sessão do desktop.");
        } else {
            logEvent("Nenhum cenário elegível no catálogo; batalha sem fundo.");
        }
    }
    arrangeTeams(party, enemies);
    double youngest = 1.6;
    for (const auto &id : party + enemies)
        youngest = std::min(youngest, manager.instances[id].age);
    battleElapsed = youngest - 1.6;
    battleNames.clear();
    for (const auto &id : party + enemies)
        battleNames[id] = catalog.find(manager.instances[id].species)->name;
    return true;
}

void Service::advanceBattle() {
    const bool wasActive = battle.active();
    const int previousTurn = battle.turn();
    if (const auto impact = battle.advance(); impact) {
        if (!windows.contains(impact->target))
            syncWindows();
        if (auto *window = windows.value(impact->target)) {
            if (!impact->visual.isEmpty())
                window->showBattleEffect(impact->visual);
            if (impact->damage || impact->missed || !impact->indicator.isEmpty())
                window->showImpact(impact->damage, impact->missed, impact->indicator);
        }
        dirty = true;
    }
    dirty = dirty || battle.turn() != previousTurn;
    if (wasActive && !battle.active() && !battle.result().isEmpty()) {
        stopHerobrineAudio();
        finishBossProgress();
        logEvent(battle.result());
        lastBattleReport = battleReportText();
        if (panel)
            panel->findChild<QPlainTextEdit *>("latestBattle")->setPlainText(lastBattleReport);
        logEvent(lastBattleReport);
        for (const auto &id : battle.levelUpPending()) {
            const auto &unit = manager.instances[id];
            logEvent(QString("%1 subiu para o nível %2").arg(catalog.find(unit.species)->name).arg(unit.stats.level));
        }
        dirty = true;
    }
}

void Service::updateBattlePresentation(qint64 now) {
    syncBattleEffects(now);
    if (desktopArena && !desktopArena->property("dspArenaPreview").toBool() && !interactionPresentationActive())
        desktopArena->fadeOut();
}

void Service::scheduleBattleTurn(double dt) {
    if (battle.active()) {
        for (const auto &id : encounterFirst + encounterSecond) {
            const auto it=manager.instances.constFind(id);
            auto *window=windows.value(id);
            if(it!=manager.instances.cend() && (it->age<1.6 || (!demonsHidden && (!window || !window->summonFinished())))) return;
        }
    }
    if (simulation::turnDue(battle.active(), battle.active() && battle.busy(), dt, battleElapsed)) {
        auto e = battle.step();
        if (!e.message.isEmpty()) {
            logEvent(e.message);
            if (auto *window = windows.value(e.actor); window && e.skill != "lost")
                window->showMoveName(e.skill);
        }
    }
}

} // namespace dsp
