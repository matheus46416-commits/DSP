#pragma once
#include <QJsonObject>
#include <QMap>
#include <QStringList>
#include <QtMath>
#include <QJsonArray>

namespace dsp {
inline QStringList describeSkill(const QJsonObject &move, int maxHp) {
    const auto value = [&](const char *key) { return move.value(key).toString(); };
    const auto number = [&](const char *key, int fallback = 0) { return move.value(key).toInt(fallback); };
    const auto effect = value("effect");
    const QMap<QString, QString> targets{{"self", "o próprio usuário"}, {"ally", "um aliado"},
        {"allies", "todos os aliados vivos"}, {"enemy", "um inimigo"}, {"enemies", "todos os inimigos vivos"},
        {"fallen", "um aliado derrotado"}, {"random", "inimigos escolhidos ao acaso"}};
    const auto target = targets.value(value("target"), "o alvo");
    const auto percent = [](double ratio) { return QString::number(100 * ratio, 'g', 4) + "%"; };
    QStringList result;
    if (!value("description").isEmpty())
        result << value("description");
    if (effect == "heal") {
        const double rate = move.value("heal").toDouble();
        result << (rate >= 1. ? QString("Restaura todo o HP de %1.").arg(target)
                             : QString("Cura %1 em %2 do HP máximo mais o dobro da Magia do usuário.").arg(target, percent(rate)));
    } else if (effect == "stage") {
        const QMap<QString, QString> stats{{"attack", "ataque"}, {"defense", "defesa"},
            {"magic", "magia"}, {"evasion", "evasão"}, {"accuracy", "precisão"}};
        QStringList affected;
        for (const auto &entry : move.value("stages").toArray())
            affected << stats.value(entry.toString(), entry.toString());
        if (affected.isEmpty())
            affected << stats.value(value("stage"), value("stage"));
        const int delta = number("delta");
        result << QString("%1 %2 em %3 estágio(s) para %4.")
            .arg(delta < 0 ? "Reduz" : "Aumenta", affected.join(", ")).arg(qAbs(delta)).arg(target);
    } else if (effect == "revive")
        result << QString("Ressuscita um aliado derrotado com %1 do HP máximo.").arg(percent(move.value("reviveRate").toDouble(1)));
    else if (effect == "death")
        result << QString("Pode derrotar %1 instantaneamente. Chance base de %2%.").arg(target).arg(number("chance"));
    else if (effect == "barrier")
        result << (value("barrier") == "physical" ? "Protege contra o próximo ataque físico refletível."
                                                  : "Protege contra o próximo ataque mágico refletível.");
    else if (effect == "cleanse") {
        QStringList statuses;
        for (const auto &entry : move.value("statuses").toArray())
            statuses << entry.toString();
        result << QString("Remove de %1 as condições %2.").arg(target, statuses.join(", "));
    } else if (effect == "clearPositive")
        result << "Remove os aumentos de atributos da equipe inimiga.";
    else if (effect == "clearNegative")
        result << "Remove as reduções de atributos da própria equipe.";
    else if (effect == "focus" || effect == "magicFocus")
        result << QString("Multiplica por 2,5 o dano do próximo ataque %1 do usuário.").arg(effect == "focus" ? "físico" : "mágico");
    else if (effect == "tetraja")
        result << "Protege os aliados vivos contra a próxima tentativa de morte instantânea.";
    else if (effect == "extraTurn")
        result << "Permite ao usuário agir novamente na fase atual.";
    else if (effect == "summon")
        result << QString("Invoca %1 para a equipe do usuário.").arg(value("summon"));
    else if (effect == "passive") {
        result << "Habilidade passiva. Funciona automaticamente.";
        if (move.value("teamIceProtect").toBool())
            result << "Concede resistência a gelo aos aliados da equipe.";
        if (const int chance = number("poisonOnDefeat"); chance > 0)
            result << QString("Ao cair, tem %1% de chance base de envenenar quem o derrotou.").arg(chance);
        if (move.value("victoryCry").toBool())
            result << "Restaura HP e SP ao vencer a batalha.";
        if (const int critical = number("baseCritical"); critical > 0)
            result << QString("Usa %1% como chance base de crítico no ataque básico.").arg(critical);
        if (const int initiative = number("initiativeBonus"); initiative > 0)
            result << QString("Acrescenta %1 à iniciativa.").arg(initiative);
        if (move.value("openingFear").toBool())
            result << "Aplica medo por 1 turno no início do combate aos inimigos suscetíveis.";
        if (const int curse = number("cursePerTurn"); curse > 0)
            result << QString("Tem %1% de chance base de causar maldição a cada turno.").arg(curse);
        for (const auto &[key, verb] : {std::pair{"immunities", "Concede imunidade"},
                                       {"statusResist", "Concede resistência"}}) {
            QStringList entries;
            for (const auto &entry : move.value(key).toArray())
                entries << entry.toString();
            if (!entries.isEmpty())
                result << QString("%1 contra %2.").arg(QString::fromUtf8(verb), entries.join(", "));
        }
    }
    else if (effect != "status" && move.contains("power")) {
        const int hits = number("hits", 1), maxHits = number("maxHits", hits);
        const QMap<QString, QString> elements{{"physical", "físico"}, {"fire", "de fogo"},
            {"ice", "de gelo"}, {"elec", "elétrico"}, {"force", "de força"}, {"light", "de luz"},
            {"dark", "de trevas"}, {"almighty", "Almighty"}};
        result << QString("Ataca %1 com dano %2. Potência base %3.")
            .arg(target, elements.value(value("element"), value("element")), QString::number(move.value("power").toDouble()));
        if (maxHits > hits)
            result << QString("Acerta de %1 a %2 vezes.").arg(hits).arg(maxHits);
        else if (hits > 1)
            result << QString("Acerta %1 vezes.").arg(hits);
    }
    const QMap<QString, QString> conditions{
        {"panic", "Por 2 turnos, substitui os golpes especiais por ataques básicos contra alvos aleatórios, inclusive aliados."},
        {"mute", "Impede o uso de golpes que custam SP por 1 turno."},
        {"sleep", "Faz o alvo perder suas ações por 3 a 9 turnos."},
        {"shock", "Faz o alvo perder sua ação por 1 turno."},
        {"freeze", "Congela o alvo e faz com que perca sua ação por 1 turno."},
        {"charm", "Por 2 turnos, faz o alvo atacar aliados ou tentar curar um inimigo."},
        {"poison", "Envenena o alvo por 3 a 9 turnos, causando de 5 a 10 de dano por turno."},
        {"absence", "Retira o alvo do combate por 2 turnos."},
        {"stone", "Petrifica o alvo e impede suas ações até que a condição seja removida."},
        {"curse", "Amaldiçoa o alvo por 3 turnos e drena 1/12 do HP máximo a cada turno."},
        {"fear", "Reduz a precisão em 15 pontos por 1 turno."},
        {"infection", "Transforma o alvo em Zombie do Minecraft e o recruta para a equipe do usuário."}};
    if (move.value("charge").toBool())
        result << "Usa a primeira ação para carregar e executa o golpe na próxima.";
    for (const auto &[key, description] : {std::pair{"hpDrain", "Recupera %1 do dano causado em HP."},
            {"mpDrain", "Drena SP do alvo em valor equivalente a %1 do dano causado."},
            {"recoil", "O usuário recebe %1 do dano causado como recuo."},
            {"healOnDefeat", "Recupera %1 do HP máximo ao derrotar um inimigo."}}) {
        if (const double rate = move.value(key).toDouble(); rate > 0.)
            result << QString::fromUtf8(description).arg(percent(rate));
    }
    if (const int chance = number("buffClearChance"); chance > 0) {
        result << QString("Tem %1% de chance de remover os aumentos de atributos do time inimigo.").arg(chance);
        if (const int turns = number("unstableTerrainTurns"); turns > 0)
            result << QString("Quando isso acontece, reduz a precisão inimiga em 12 pontos por %1 turno(s).").arg(turns);
    }
    if (move.value("lightBurn").toBool())
        result << "Ao receber dano de luz, sofre queimadura por 3 turnos e perde 1/12 do HP máximo a cada turno.";
    if (move.value("elecChargeBoost").toBool())
        result << "Ao ser atingido por eletricidade, transforma-se em Creeper carregado.";
    const auto status = value("status");
    if (!status.isEmpty()) {
        result << QString("%1 de chance base de aplicar a condição a %2. %3")
            .arg(QString::number(number("chance")) + "%", target, conditions.value(status, status));
    }
    QStringList costs;
    if (const int sp = number("cost"); sp > 0)
        costs << QString("%1 SP").arg(sp);
    if (const double hp = move.value("hpPercent").toDouble(); hp > 0)
        costs << QString("%1 HP (%2% do HP máximo)").arg(qCeil(maxHp * hp / 100.)).arg(hp);
    if (move.value("sacrifice").toBool())
        costs << "sacrifica o usuário";
    if (effect != "passive")
        result << (costs.isEmpty() ? "Sem custo de HP ou SP." : "Consome " + costs.join(" + ") + ".");
    return result;
}
}
