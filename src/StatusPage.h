#pragma once

#include "Core.h"
#include "SkillDescription.h"
#include <QString>
#include <QFile>

namespace dsp {
inline QString demonPage(const DemonSpecies &species, const DemonInstance *unit,
                         const QString &portrait, bool lore) {
    const auto escape = [](const QString &s) { return s.toHtmlEscaped(); };
    const DemonInstance initial;
    const auto caps = (unit ? *unit : initial).effectiveStats(species);
    QString heading = escape(species.name);
    if (unit && unit->chargedCreeper)
        heading += " · Carregado";
    QString body;
    if (lore) {
        const auto story = species.lore.trimmed();
        body = "<h2>Lore</h2>";
        if (story.isEmpty()) {
            body += "<p>Este personagem ainda não tem uma lore cadastrada.</p>";
            if (!species.description.isEmpty())
                body += "<h3>Descrição do catálogo</h3><p>" + escape(species.description) + "</p>";
        } else {
            for (const auto &paragraph : story.split("\n\n", Qt::SkipEmptyParts))
                body += "<p>" + escape(paragraph) + "</p>";
        }
    } else {
        body = unit ? "<p class='race'>Instância ativa</p>" : "<p class='race'>Nível mínimo da espécie</p>";
        body += QString("<p class='vitals'><b>Nv. %1</b><b class='hp'>HP %2/%3</b>"
                       "<b class='sp'>SP %4/%5</b></p>")
                   .arg(caps.level).arg(unit ? unit->stats.hp : caps.hp).arg(caps.hp)
                   .arg(unit ? unit->stats.mp : caps.mp).arg(caps.mp);
        body += "<dl>";
        const std::pair<const char *, int> stats[] = {
            {"Força", caps.attack}, {"Magia", caps.magic}, {"Vitalidade", caps.defense},
            {"Agilidade", caps.speed}, {"Sorte", caps.luck}};
        for (const auto &[name, value] : stats)
            body += QString("<div><dt>%1</dt><dd><b>%2</b><meter min='0' max='99' value='%3'>"
                            "%2 de 99</meter></dd></div>")
                        .arg(QString::fromUtf8(name)).arg(value).arg(qBound(0, value, 99));
        body += "</dl>";
        if (!species.elementalRules.isEmpty()) {
            QStringList rules;
            for (auto i = species.elementalRules.begin(); i != species.elementalRules.end(); ++i)
                rules << escape(i.key()) + " · " + escape(i.value().toString());
            body += "<h2>Afinidades</h2><p>" + rules.join(" / ") + "</p>";
        }
        QString details;
        for (const bool unlocked : {true, false}) {
            body += unlocked ? "<h2>Habilidades liberadas</h2>" : "<h2>Próximos desbloqueios</h2>";
            QString list;
            for (int i = 0; i < species.skills.size(); ++i) {
                const auto &key = species.skills[i];
                if (species.skillUnlocked(key, caps.level) != unlocked)
                    continue;
                const auto move = species.skillDetails.value(key).toObject();
                const auto name = escape(move.value("name").toString(key));
                const auto level = QString::number(species.unlockLevels.value(key, species.stats.level));
                const auto anchor = "movimento-" + QString::number(i);
                list += "<li><a href='#" + anchor + "'>" + name + "</a><small>Nv. " + level + "</small></li>";
                details += "<h3 id='" + anchor + "'><a name='" + anchor + "'></a>" + name + "</h3>";
                for (const auto &line : describeSkill(move, caps.hp))
                    details += "<p>" + escape(line) + "</p>";
            }
            body += list.isEmpty() ? "<p>Nenhum movimento nesta lista.</p>" : "<ul>" + list + "</ul>";
        }
        if (!details.isEmpty())
            body += "<section class='moves'><h2>Detalhes dos movimentos</h2>" + details + "</section>";

    }
    const auto art = portrait.isEmpty() ? QString() :
        "<aside><img src=\"" + escape(portrait) + "\" alt=\"" + heading + "\"></aside>";
    QFile font(":/vfx/arena/dsp-pixel.ttf");
    const QString pixelFont = font.open(QIODevice::ReadOnly)
        ? QString::fromLatin1(font.readAll().toBase64()) : QString();
    return QStringLiteral(R"HTML(<!doctype html><html lang="pt-BR"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1"><title>%1 · DSP</title>
<style>
@font-face{font-family:'DSP Pixel';src:url(data:font/ttf;base64,%8) format('truetype')}
:root{color-scheme:dark;--line:#505a70;--muted:#bdc5d5}
*{box-sizing:border-box}body{margin:0;background:#101219;color:#f0f2fa;font:16px "DSP Pixel",monospace;padding:clamp(12px,5vw,56px)}
main{max-width:960px;margin:auto;border:1px solid #657086;background:linear-gradient(146deg,#303b50 0,#1a2130 40%,#141820 75%,#263546);box-shadow:0 18px 50px #0008}
header,footer{padding:12px clamp(16px,4vw,32px);background:#12162188}header{border-bottom:1px solid var(--line);letter-spacing:.13em}footer{border-top:1px solid var(--line)}
.grid{display:grid;grid-template-columns:minmax(0,1fr) minmax(180px,.65fr);gap:24px;padding:clamp(16px,4vw,32px)}.grid:not(:has(aside)){grid-template-columns:minmax(0,1fr)}
h1,h2,h3,p{margin:0 0 12px}h1{font-size:clamp(24px,5vw,36px)}h2,h3{font-size:1rem}p{line-height:1.5;white-space:pre-line}
.race,small{color:var(--muted)}.vitals{display:flex;gap:14px;flex-wrap:wrap}.hp{color:#ffb3ae}.sp{color:#b0e7ff}
dl{margin:0 0 20px;max-width:440px}dl div{display:grid;grid-template-columns:95px 1fr;align-items:center;min-height:28px}dt{color:#bdddcf}
dd{margin:0;display:flex;align-items:center;gap:8px}dd b{min-width:2ch;text-align:right}meter{width:100%;height:13px;background:#100f19;border:1px solid #747b8c}
meter::-webkit-meter-bar{background:#100f19;border:0;border-radius:0}meter::-webkit-meter-optimum-value{background:repeating-linear-gradient(90deg,#eca6a4 0 5px,#633f4a 5px 6px)}meter::-moz-meter-bar{background:repeating-linear-gradient(90deg,#eca6a4 0 5px,#633f4a 5px 6px)}
ul{display:grid;grid-template-columns:repeat(auto-fit,minmax(min(160px,100%),1fr));list-style:none;padding:0;gap:5px;margin:0}li{padding:6px 10px;background:linear-gradient(#394254,#242938);border:1px solid var(--line);overflow-wrap:anywhere}small{display:block}
.moves{margin-top:24px}.moves h3:target{outline:2px solid #b0e7ff}li a{display:block;padding:2px;border:0;background:transparent;text-decoration:underline}
aside{display:grid;place-items:center;min-height:240px;background:radial-gradient(ellipse,#61708746,transparent 68%)}img{max-width:100%;width:260px;max-height:420px;object-fit:contain}
a{display:inline-flex;padding:9px 16px;background:#344258;border:1px solid #7d8ca8;color:#fff;text-decoration:none}a:hover,a:focus-visible{background:#526781}
@media(max-width:640px){.grid{grid-template-columns:1fr}aside{min-height:0}img{max-height:210px}}
</style></head><body><main><header>%2</header><div class="grid"><section>
<p class="race">%3</p><h1>%1</h1>%4</section>%5</div>
<footer><a href="%6">%7</a></footer></main></body></html>)HTML")
        .arg(heading, lore ? "LORE" : "STATUS", escape(species.alignment.isEmpty() ? species.race : species.race + " · " + species.alignment), body, art,
             lore ? "status.html" : "lore.html", lore ? "Voltar aos atributos" : "Ver lore", pixelFont);
}
}
