#include "Service.h"
#include "SimulationPolicies.h"
#include "BossAppearancePolicy.h"
#include "DesktopArena.h"
#include <QDialog>
#include <QPlainTextEdit>
#include <QDateTime>
#include <algorithm>

namespace dsp {
const QList<QStringList> Service::bossEncounters{
    {"Forneus"}, {"Nekomata"}, {"Troll"}, {"Matador"}, {"Orthrus"}, {"Yaksini"},
    {"Thor"}, {"Dante"}, {"RaidouKuzunohaXIV"}, {"Daisoujou"}, {"KoppaTengu", "Incubus"},
    {"Eligor"}, {"Berith"}, {"Kaiwan", "Kaiwan", "Kaiwan"}, {"Ose"}, {"HellBiker"}, {"Mizuchi"},
    {"SuiKi"}, {"KinKi"}, {"FuuKi"}, {"OngyoKi"}, {"WhiteRider"}, {"RedRider"},
    {"Clotho"}, {"Lachesis"}, {"Atropos"}, {"Clotho", "Lachesis", "Atropos"}, {"BlackRider"}, {"PaleRider"},
    {"Dante"}, {"RaidouKuzunohaXIV"}, {"Girimekhala"}, {"Sakahagi"}, {"MotherHarlot"},
    {"Mara"}, {"BlackFrost"}, {"Aciel"}, {"Albion", "Luvah", "Urizen", "Tharmus", "Urthona"},
    {"Skadi"}, {"Futomimi"}, {"Uriel", "Gabriel", "Raphael"}, {"Trumpeter"},
    {"Bishamonten"}, {"Surt"}, {"Mada"}, {"Mot"}, {"Mitra"}, {"Beelzebub"}, {"Metatron"},
    {"Samael"}, {"Ahriman"}, {"Noah"}, {"Bishamonten", "Zouchouten", "Jikokuten", "Koumokuten"},
    {"Thor"}, {"BaalAvatar", "OseHallel", "FlaurosHallel"}, {"Kagutsuchi"},
    {"EnderDragon"}, {"MasterHand"}, {"Cyberdemon"}, {"SpiderMastermind"}
};

// Keep repetitions for the number of victories required by each species.
const QStringList Service::bossSpecies = [] {
    QStringList ids;
    for (const auto &team : bossEncounters) ids += team;
    ids.append("Herobrine"); // Separate encounter triggered by sightings.
    return ids;
}();

QStringList Service::nextBossTeam() const {
    const auto unlocked = config.values["bossUnlocks"].toArray();
    const auto wins = config.values["bossWins"].toObject();
    const auto available = catalog.ids();
    QHash<QString, int> appearances;
    for (const auto &team : bossEncounters) {
        QStringList present;
        bool pending = false;
        for (const auto &id : team) {
            if (!available.contains(id)) continue;
            present.append(id);
            const int number = ++appearances[id];
            if (!unlocked.contains(id) && wins.value(id).toInt() < number)
                pending = true;
        }
        if (pending) {
            const int level = protagonistLevel();
            for (const auto &id : present) {
                const auto *definition = catalog.find(id);
                if (!definition) continue;
                int catalogLevel = definition->stats.level;
                for (const int unlock : definition->unlockLevels)
                    catalogLevel = std::max(catalogLevel, unlock);
                const int appearance = wins.value(id).toInt();
                const int encounterLevel = simulation::bossEncounterLevel(id, appearance, catalogLevel);
                if (level < simulation::bossCampaignMinimumLevel(id, appearance, encounterLevel))
                    return {};
            }
            return present;
        }
    }
    return {};
}

QStringList Service::temporaryBossIds() const {
    if (encounterBossId.isEmpty()) return {};
    auto ids = encounterSecond.isEmpty() ? QStringList{encounterBossId} : encounterSecond;
    for (auto it = manager.instances.cbegin(); it != manager.instances.cend(); ++it)
        if (!it->playerOwned && battle.encounterTeam(it.key()) == 2 && !ids.contains(it.key()))
            ids.append(it.key());
    return ids;
}

bool Service::startBattle(const QStringList &first, const QStringList &second, QString *error, bool herobrine) {
    if (paused || creeperInteraction.anyCharging() || !pendingInteractionDamage.isEmpty()) {
        if (error)
            *error = paused ? "Retome a simulação antes de batalhar." :
                "Aguarde o término dos efeitos de interação.";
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
            return streaks.value(id).toInt() >= BossThreshold;
        });
    };
    QStringList party = first, enemies = second;
    QStringList bosses;
    if (!herobrine && (qualified(first) || qualified(second)))
        bosses = nextBossTeam();
    if (herobrine) {
        if (!catalog.ids().contains("Herobrine") || config.values["herobrineSightings"].toInt() < 5 || unlocked.contains("Herobrine")) {
            if (error)
                *error = "Herobrine ainda não está disponível.";
            return false;
        }
        bosses = {"Herobrine"};
    } else if (!qualified(first) && qualified(second)) {
        party = second;
    }
    const QString bossName = bosses.value(0);
    if (!bosses.isEmpty()) {
        const int required = int(manager.instances.size() + bosses.size());
        if (required > DemonManager::MaxActive) {
            if (error) *error = QString("Libere %1 vaga(s) para enfrentar o grupo de chefes.")
                                    .arg(required - DemonManager::MaxActive);
            return false;
        }
        const int limit = manager.limit;
        const auto placement = manager.findSpawnPosition;
        manager.limit = std::max(limit, required);
        manager.findSpawnPosition = {};
        enemies.clear();
        const auto bossWins = config.values["bossWins"].toObject();
        for (const auto &name : bosses) {
            const auto id = manager.summon(name, QPoint{}, error);
            if (id.isEmpty()) break;
            enemies.append(id);
            const auto *definition = catalog.find(name);
            auto &boss = manager.instances[id];
            boss.playerOwned = false;
            int level = definition->stats.level;
            for (int unlock : definition->unlockLevels)
                level = std::max(level, unlock);
            const int appearance = simulation::bossAppearanceForFormation(name, bosses, bossWins.value(name).toInt());
            level = simulation::bossEncounterLevel(name, appearance, level);
            boss.levelsGained = std::max(0, level - definition->stats.level);
            boss.stats = boss.effectiveStats(*definition);
            boss.stats.level = level;
            if (const auto vitals = simulation::bossAppearanceVitals(name, appearance))
                boss.setEncounterVitals(vitals->hp, vitals->mp);
            boss.tactic = "attack";
        }
        manager.limit = limit;
        manager.findSpawnPosition = placement;
    } else {
        party = first;
    }
    if (qEnvironmentVariableIntValue("DSP_BENCHMARK_CONTROLLED") != 1) {
        // Player-owned summons can never be opponents. Move any supplied
        // allied instance from the requested second side back to Demi-Fiend.
        const auto requestedEnemies = enemies;
        for (const auto &id : requestedEnemies) {
            const auto unit = manager.instances.constFind(id);
            if (unit != manager.instances.cend() && unit->playerOwned) {
                enemies.removeAll(id);
                if (!unit->removing && unit->stats.hp > 0 && !party.contains(id)) party.append(id);
            }
        }
        const QString protagonist = protagonistInstanceId();
        if (protagonist.isEmpty()) {
            if (error) *error = "Demi-Fiend indisponível; restaure o último checkpoint antes da batalha.";
            return false;
        }
        party.removeAll(protagonist);
        party.prepend(protagonist);
        enemies.removeAll(protagonist);
        for (auto it = manager.instances.cbegin(); it != manager.instances.cend(); ++it) {
            if (it.key() == protagonist || it->species != "DemiFiend") continue;
            party.removeAll(it.key());
            enemies.removeAll(it.key());
        }
        if (enemies.isEmpty()) {
            if (error) *error = "O Time 2 precisa conter pelo menos um adversário que não seja Demi-Fiend.";
            return false;
        }
    }
    const int bossAppearance = bosses.isEmpty() ? 0 :
        config.values["bossWins"].toObject().value(bossName).toInt();
    if ((!bosses.isEmpty() && enemies.size() != bosses.size()) ||
        !battle.start(party, enemies, error, !demonsHidden, !bosses.isEmpty(), bossAppearance)) {
        if (!bosses.isEmpty())
            for (const auto &id : enemies) manager.instances.remove(id);
        return false;
    }
    for (const auto &id : enemies)
        if (manager.instances.contains(id)) manager.instances[id].playerOwned = false;
    encounterBossId = bosses.isEmpty() ? QString{} : enemies.first();
    encounterBossSpecies = bossName;
    encounterBossTeam = bosses;
    encounterFirst = party;
    encounterSecond = enemies;
    encounterSpeciesById.clear();
    for (const auto &id : party + enemies)
        if (manager.instances.contains(id))
            encounterSpeciesById.insert(id, manager.instances.value(id).species);
    for(auto &item:fallingItems) item->window->hide();
    applyOpeningItems(party+enemies);
    for (int team : {0, 1})
        if (battle.hasSnowWard(team))
            logEvent(QString("Manto de Neve: time %1 recebeu resistência a Gelo.").arg(team == 0 ? "A" : "B"));
    desktopArena.reset();
    if (!bosses.isEmpty() || config.values["desktopArena"].toBool(true)) {
        const ArenaDefinition *definition = nullptr;
        if (QStringList{"Dante", "RaidouKuzunohaXIV", "Thor", "Bishamonten"}.contains(bossName)) {
            const bool second = config.values["bossWins"].toObject().value(bossName).toInt() > 0;
            definition = arenaCatalog.find("boss-" + bossName + (second ? "-second" : ""));
        }
        if (!definition) definition = arenaCatalog.select(bossName,unlockedArenaBosses());
        if (definition) {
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
    const auto startEffect = [this](const CombatImpact &impact) {
        if (!windows.contains(impact.target))
            syncWindows();
        if (auto *window = windows.value(impact.target))
            window->showBattleEffect(impact.visual, impact.skill);
    };
    const auto effectPlaying = [this](const QString &id) {
        const auto *window = windows.value(id);
        return !demonsHidden && window && window->battleEffectInProgress();
    };
    if (const auto impact = battle.advance(startEffect, effectPlaying); impact) {
        if (!windows.contains(impact->target))
            syncWindows();
        if (auto *window = windows.value(impact->target)) {
            if (impact->damage || impact->missed || !impact->indicator.isEmpty())
                window->showImpact(impact->damage, impact->missed, impact->indicator);
        }
        dirty = true;
    }
    dirty = dirty || battle.turn() != previousTurn;
    if (wasActive && !battle.active() && !battle.result().isEmpty()) {
        stopHerobrineAudio();
        if (protagonistWasDefeated()) {
            const QString checkpointName = config.values["checkpointBoss"].toString();
            const auto pendingLevels = battle.levelUpPending();
            const auto pendingCelebrations = battle.postBattlePending();
            for (const auto &id : pendingLevels) battle.completeLevelUp(id);
            for (const auto &id : pendingCelebrations) battle.completeLevelUp(id);
            if (battle.drawPresentationPending()) battle.completeDraw();
            if (!restoreCampaignCheckpoint())
                initializeCampaign();
            lastBattleReport = QString("Demi-Fiend foi derrotado. O progresso posterior foi perdido; retorno ao checkpoint %1.")
                                   .arg(checkpointName.isEmpty() ? QStringLiteral("inicial") : checkpointName);
            logEvent(lastBattleReport);
            syncWindows();
            dirty = true;
            if (desktopArena) desktopArena->fadeOut();
            return;
        }
        finishBossProgress();
        if (!encounterBossId.isEmpty() && battle.result() == "Time A venceu")
            captureCampaignCheckpoint(encounterBossSpecies);
        logEvent(battle.result());
        lastBattleReport = battleReportText();
        if (panel)
            panel->findChild<QPlainTextEdit *>("latestBattle")->setPlainText(lastBattleReport);
        logEvent(lastBattleReport);
        for (const auto &id : battle.levelUpPending()) {
            const auto &unit = manager.instances[id];
            logEvent(QString("%1 subiu para o nível %2").arg(catalog.find(unit.species)->name).arg(unit.stats.level));
        }
        cleanupEncounterOpponents();
        dirty = true;
    }
}

void Service::cleanupEncounterOpponents() {
    for (const auto &id : encounterSecond) {
        const auto unit = manager.instances.constFind(id);
        if (unit == manager.instances.cend() || unit->playerOwned) continue;
        if (auto *window = windows.take(id)) retireOverlay(window);
        assignedTeams.remove(id);
        encounterFacing.remove(id);
        crashMotion.remove(id);
        manager.instances.remove(id);
    }
    encounterSpeciesById.clear();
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
