# Mecânicas-alvo e contratos auditados

Este documento separa o comportamento observado do código dos contratos ainda pendentes. Não afirma números originais de Nocturne sem evidência documental.

## Estado do código (fato confirmado no checkout)
- Catálogo de produção: arquivos individuais `catalog/characters/*.json`; `catalog/demons.json` é manifesto/import histórico. `DemonCatalog::load` valida os campos e `skillDetails`; os dados compilados incluem níveis, unlocks, afinidades, regras elementais e detalhes de habilidades.
- Auditoria estática de 266 definições individuais: stats base HP 18–40000, SP 9–32767, STR/MAG/VIT/AGI/LUK 1–42 (intervalo real observado; contrato do loader aceita HP/SP até 100000 e os cinco atributos até 99). Afinidades presentes usam `weak`, `resist`, `null`, `repel` e `drain`; ausência significa normal. Skills usam alvos `enemy/enemies/ally/allies/self/random` e efeitos variados, inclusive extensões DSP.
- Contrato moderno de skill no loader: custo inteiro 0–100000; target entre `enemy/enemies/ally/allies/self/random`; effect entre handlers do controlador. `chance`, `baseAccuracy`, `baseCritical`, `critical`, `hpPercent`, `deathChance`, `buffClearChance` são inteiros 0–100; `delta` -4–4; `hits`/`maxHits` 1–100; `duration` 1–100; `count` 1–8. `power` e `heal` são números finitos 0–100; razões (`mpDrain`, `hpDrain`, `reviveRate`, `healOnDefeat`, `lifeAid`, `recoil`, `deathBelowRatio`) ficam em 0–1.
- Campos string, booleanos e arrays conhecidos por `skillDetails` são validados estruturalmente; `statuses`, `stages` e `immunities` devem ser arrays de strings. Isso evita coerções padrão do Qt esconderem erro de tipo.
- Esses domínios são contrato de dados DSP construído sobre o uso observado no código e valores presentes em 1.785 detalhes/266 fichas. São limites defensivos, não fórmulas nem limites originais de Nocturne. `catalog-audit`, `character-definitions` e `nocturne-roster` passam com o catálogo presente.
- O loader também rejeita `minLevel`, atributos, custo e `unlockLevel` não inteiros/fora dos limites, `skillDetails` de tipo inválido/efeito não implementado e afinidade desconhecida. Isso valida sintaxe e domínio, não balanceamento nem fidelidade ao jogo original.
- Pierce agora ignora resist/null/drain para dano físico e híbrido físico-Almighty, mas não ignora Repel ou barreiras. Demi-Fiend recebe a passiva no nível 80 como adaptação DSP sem Magatama; o nível é decisão local, pois o guia vincula Pierce a Magatama e não confirma nível.
- `Stats` guarda HP/MP, ataque/defesa/velocidade/nível/magia/sorte. `DemonInstance` persiste nível efetivo via `levelsGained` e XP restante; crescimento é calculado a partir da espécie e há regra especial para Demi-Fiend e progressão de equipamento.
- Skills liberam por nível e suas definições vêm de JSON; ação disponível também pode depender de estado e recursos no combate.
- `TeamBattleController` recebe RNG opcional, resolve ações e pode adiar aplicação visível de dano. Estados, barreiras, estágios, Focus e Press Turn estão no controlador.
- F2 (fato do código): o core produz `CombatImpact` e controla ações pendentes, feedback e dano adiado; `Service::advanceBattle` conecta efeitos de widgets por callbacks. Em ataque de área, todos os efeitos iniciam e todos precisam terminar antes do primeiro impacto aplicar HP; cancelamento aplica qualquer snapshot já resolvido para não perder dano. Relatórios detalhados são agregados em `Service::battleReportText`. Os testes de regra usam função RNG injetada.
- F4 (fato do código preservado): `simulation::hitChance` agora calcula `clamp(base + 2*(AGI atacante − AGI defensor) + 7*vantagem de stage − 30*blind − 15*fear − 12*terreno instável − 18*emboscada, 25, 99)`. A extração mantém a regra já existente e usa intermediário 64-bit para entrada extrema; os coeficientes são DSP, sem atribuição de fórmula original.
- F4 (fato do código DSP, extraído para policies puras): HP cost = `ceil(maxHP * hpPercent / 100)`; cura = `round(maxHP * healRate + 2 * casterMAG)` com rate ≥ 1 restaurando o HP máximo; chance crítica usa `baseCritical` diretamente quando presente; sem esse campo, usa `5 + trunc(LUK/3) + critical`; acertos variam uniformemente entre `hits` e `maxHits` via RNG do controller; potência aleatória atual é uniforme inteira de 1 a `randomPowerMax`. Dano arredonda ao inteiro mais próximo depois de compor proteção (mínimo 1 antes dos multiplicadores), STR/MAG/stages, weakness/resistance, Focus 2.5x, segundo elemento, potência aleatória, airborne, curse, crítico e berserk. Policies protegem extremos e valores inválidos sem alterar campos válidos do catálogo.
- Targets continuam resolvidos pelo controller (single/all/random/self), e não pelo renderer. Escopo e alvos manuais/em área têm testes de integração; sorteios usam RNG injetável.
- `counter` em várias fichas é passiva com `nocturneUnsupported: true` e não possui handler ativo. É fato do catálogo/runtime, não uma fórmula esquecida nem confirmação de ausência no Nocturne; implementar counter agora exigiria uma decisão explícita de gameplay e regra sem fonte. Focus/Pierce e passivas consultadas pelo dano permanecem cobertos em integração.
- Fase 5 (fato do código): `affinityDamageMultiplier` aplica weak 1.5, resist 0.5 salvo `ignoreResistance`, normal 1 e null 0. Repel/drain ficam neutros nessa função e seguem fluxos de reflexão/absorção. A policy `resolveAffinityRule` registra a prioridade atualmente usada pelo controller: barreira → ward → Pierce elegível. Barreira gera repel; ward pode sobrepor com null; Pierce físico/híbrido normaliza resist/null/drain mas não repel. `almighty` ignora barreiras; regras affinity almighty explícitas continuam lidas do catálogo. Snow Ward, Physical Resistance e Full Diamond Set podem converter weak/normal em resist antes da resolução. Esses números e prioridades são fatos DSP, não fórmula original confirmada.
- Press Turn (fato do código): start entrega um ícone cheio por membro ativo. Normal consome um (meio primeiro); Penalty consome dois; Bonus converte cheio em meio, ou consome o meio que restou; Pass converte cheio em meio apenas sem meio existente, caso contrário consome meio; EndPhase limpa ambos. Quando vários alvos/hits produzem outcomes, o enum atual escolhe o outcome mais severo (`Normal < Pass < Bonus < Penalty < EndPhase`). `combinePressOutcomes` torna essa agregação explícita. Reflexão termina a fase, Null/Drain/miss aplicam penalty, weakness/critical dão bonus. O material local cita uso de Press Turns, mas não confirma cada transição/precedência exata; a tabela detalhada é a regra DSP preservada.
- Fase 6 iniciada: `stageAfterDelta` limita qualquer estágio em -4..+4 com soma 64-bit; `stageMultiplier` usa `1 + .15 × stage` após aplicar o mesmo limite. O core usa ambos para buffs/debuffs, evasão pessoal e dano. Limite inferior de evasão pessoal foi corrigido para não acumular abaixo de -4.
- Saves antigos sem campos de progressão são aceitos por defaults; `DemonManager::restore` preserva HP/MP e níveis ganhos, com conversão de IDs legados.
- Save legado sem `experience` restaura XP restante como zero.

## XP e crescimento após auditoria corretiva (referências e aproximações DSP)
- `DemonInstance::experience` armazena XP restante até o próximo nível e persiste como inteiro não negativo; saves antigos defaultam para zero.
- Limiar Demi-Fiend: `max(100, level × 100)` XP antes da promoção (baseline DSP). Demônios usam o multiplicador aproximado do guia ENC `(160 − nível-base)/60` sobre esse baseline, arredondado para cima; o guia dá exemplos e chama a razão de aproximada, portanto isso não é tabela original exata. A cada nível, a regra pode atravessar vários limiares e segue limitada por level/gainLimit.
- Recompensa de combate: baseline DSP `max(1, floor(100 × soma dos níveis derrotados / quantidade derrotada))`; conjunto vazio mantém 100. ENC documenta fator 10/13 quando `DF > eLv + 5` e 5/9 quando `DF > eLv + 11`. O DSP aplica o limiar à média inteira dos inimigos derrotados; grupos mistos e truncamento inferior são uma aproximação de integração. Diferença até cinco níveis e inimigos acima do DF preservam o baseline, sem bônus. O antigo fator linear de 5% e chefe ×5 foram removidos por falta de sustentação. A flag de chefe não muda o XP.
- Sobreviventes ativos do lado vencedor recebem o mesmo XP integral. Reserva viva e de propriedade do jogador só recebe XP se tiver Watchful liberada: `floor(recompensa ativa/2)`. O guia ENC confirma 50%; para recompensa ímpar o truncamento para baixo é decisão DSP. Derrota, empate, instâncias derrotadas, inimigos e reservas sem Watchful não recebem XP.
- `playerOwned` é persistido em instâncias; inimigos são marcados como não pertencentes ao jogador ao iniciar batalha por `Service`. Save legado sem o campo assume `true` para preservar summons preexistentes; não há informação anterior suficiente para distinguir inimigos persistidos desses summons, uma ambiguidade da migração.
- Recompensa recusada para unidades derrotadas e no cap. Unlocks são avaliados após todas as promoções.
- Unidades não protagonistas mantêm `levelsGained` e XP em saves/restore e seguem as regras de revive. Se Demi-Fiend é derrotado, a campanha restaura o snapshot do último chefe vencido: elimina XP, níveis, summons e progresso de chefes posteriores ao checkpoint. Empate também causa rollback se Demi-Fiend cair.
- Demi-Fiend ganha um ponto por nível e os distribui em ciclo STR/VIT/MAG/AGI/LUK, cap 40, por não existir alocação interativa; esta sequência é decisão DSP. Demônios ganham um ponto por nível conforme o guia. Como o guia não dá pesos nem a stat preferida por criatura, o DSP usa ciclo determinístico de oito níveis: quatro pontos para o maior atributo-base (desempate pela ordem STR/MAG/VIT/AGI/LUK) e um para cada outro atributo; ganhos de nível param em 40. Isso é aproximação DSP, não cópia do RNG original. Atributos-base já acima de 40 não são reduzidos. Bônus de gear do DSP são aplicados depois, como parte do perfil crossover.
- Crescimento HP +4% e SP +3% por nível continua uma regra DSP arredondada ao inteiro mais próximo por nível acumulado; não há fórmula local de guia suficiente para substituir esses coeficientes. Gear do DSP mantém seus bônus próprios.
- Cobertura adicionada: limiares 10/13 e 5/9, fronteiras de 5/6/11/12 níveis, XP chefe sem multiplicador, arredondamento, curva por default level, extremos/cap, stat point/favorito/cap, Watchful ativo/inativo/derrotado e persistência `playerOwned`. Balanceamento de campanha segue pendente na Fase L.

## Progressão
- XP por combate para protagonista e demônios.
- Curva de nível e requisitos para o próximo nível.
- Aprendizado de habilidades e substituição quando não há espaço.
- Relação entre nível do protagonista, XP recebido e elegibilidade de encontros.

## Ações de batalha
- Categorias (física, magia elemental, cura, suporte, estados, etc.).
- Custo de HP/MP, seleção de alvo, acerto, dano, crítico e efeitos secundários.
- Afinidades por elemento: vulnerabilidade, resistência, anulação, reflexão e absorção.
- Ordem de resolução e consequências sobre economia de turnos.

## Press Turn
- Estado inicial por lado, gasto por ação e transições por acerto, fraqueza/crítico, erro, bloqueio e anulação.
- Casos de múltiplos alvos e ataques de acerto variável.
- Regras de término de turno e limites de repetição.

## Buffs, debuffs e estados
- Stages de ataque, defesa, precisão e magia são compartilhados pelo time; evasão e defesa pessoal são separados por instância. Todos limitam -4..+4 e usam soma saturada em 64 bits. Multiplicador atual do core é `1 + .15 × stage`, regra DSP preservada.
- Stages acumulam até o cap, não têm timer de turnos nos dados atuais e são limpos por Dekaja/Dekunda ou pelo reset do encontro. Taunt inclui o aumento de ataque inimigo configurado pelo campo `provoke`.
- Condições duram turnos. A ação completa do portador ocorre antes do decremento; estados que bloqueiam a ação também o fazem no último turno e poison aplica o tick antes de expirar. Poison/sleep usam 3–9 turnos do RNG injetado; absence=2, curse/berserk=3, panic/charm=2, stone não expira por timer e os demais duram um turno, salvo duração própria de item.
- Reaplicação substitui/refresca o estado único ativo. Resistência/imunidade considera affinity específica, grupo mind/nerve e passiva `pulso de ferro`; `cleanse` usa sua lista `statuses`. Estados/stages pertencem ao controlador e `start` limpa o estado do encontro anterior.
- Itens de stage usam o mesmo cap saturado; itens de condição respeitam escopo e duração próprios.

## Contrato inicial da Fase 7
- O runtime valida `skillDetails.effect` contra handlers conhecidos. O campo `nocturneUnsupported` somente pode aparecer em `effect: passive`; uma ativa com essa marca é rejeitada com erro, para não expor ao jogador uma ação sem implementação.
- Auditoria observada: 266 arquivos de personagem, 1.785 detalhes e 419 flags `nocturneUnsupported`, todos em passivas. Isso descreve o catálogo local, não cobertura de todas as rotas ou comportamento de Nocturne.

## Auditoria inicial da Fase 8
- O campo local `nocturneSource.profileType` classifica 197 fichas: `compendium` 177, `internal_boss` 15, `internal_auxiliary` 4, `protagonist_existing` 1; 69 fichas não trazem esse campo. A faixa observada de `minLevel` nas fichas com fonte é 1–99.
- Cruzamento BEST pontual: Pixie aparece no guia como inimiga level 2, igual à ficha DSP `minLevel: 2`. Matador aparece como boss com level desconhecido (`?`); a ficha DSP level 30 é `compendium`, logo não serve como prova do level de sua aparição de boss.
- Cruzamento ENC de aparições: a tabela de chefes da Mantra HQ e a tabela tardia registram Thor HP/MP 2000/3000 e 8000/3000; Dante 2400/3000 e 5000/3000. O catálogo DSP mantém fichas comuns de compêndio (Thor level 76; Dante level 80), não perfis completos de chefe. `bossAppearanceVitals` aplica somente HP/MP conforme `bossWins` (ordinal zero-based); nível, atributos secundários, afinidades e skills seguem a definição existente. Os quatro pares de HP/MP vêm do guia; a associação ordinal com vitórias é integração DSP.
- Para IDs/aparições sem dados de vitals separados, a policy retorna ausência e o runtime conserva os valores da ficha. Não se infere nível a partir do HP nem se substitui a lista de skills, pois isso exigiria overrides próprios e fonte rastreável.

## Auditoria inicial da Fase 9 — crossovers
- Snapshot local dos 69 arquivos sem `nocturneSource`: todos têm `affinities` e `skillDetails`; `minLevel` vai de 1 a 72, skills 1–11 e afinidades declaradas 0–11. “Sem marcador” não significa crossover: a lista contém personagens identificáveis como Nocturne, inclusive Alice e Imp, além de crossovers.
- Fato do catálogo/runtime: os 266 arquivos têm o mesmo schema moderno carregado por `DemonCatalog`; 265 usam o crescimento comum `legacy`, e Demi-Fiend usa `nocturne_protagonist`. Só Steve e MinecraftZombie entre os 69 têm `gearProgression`. Todos passam pelo contrato comum de combate; progression gear e o crescimento especial de Demi-Fiend são exceções locais.
- Próximo trabalho F9: atribuir proveniência dos personagens por material já presente, amostrar skills/affinities de franquias identificadas, verificar unlocks e combate misto. Não ajustar nível ou stats só pela franquia, e não deduzir origem a partir da raça demoníaca.
- Contrato executado: `DemonCatalog` carrega fichas sem marcador pelo mesmo loader; o teste novo percorre esses registros, inicia batalha mista Mario/Steve contra Pixie/Imp, confirma escolha física sobre alvos Nocturne e round-trip de HP/identidade no save. A progressão não recebe multiplicador de franquia; dados específicos de `gearProgression` permanecem aplicados pelo modelo comum.
- Fontes Nocturne locais não sustentam level/stat scaling de personagens de outras franquias. Até haver material crossover atribuível, stats/skills individuais continuam fatos do catálogo DSP e não são alegados como cânone nem reescalados.
- F9 foi validada com 69 fichas sem metadado, batalha mista determinística, ação física e save (identidade/HP; sem asserção direta de XP neste alvo). Não prova equilíbrio de campanha; isso segue para F14.

## Fase 10 — encontro aleatório, primeiro mapa observado
- `encounterSpecies` usa nível-base entre `max(1, Demi-Fiend-8)` e `min(99, Demi-Fiend+3)`; se não houver candidato, inclui todas as espécies empatadas na menor distância. A policy não recebe composição atual da equipe.
- `Service::randomEncounter` sorteia quantidade pela capacidade e grupo existente, adiciona novas espécies do pool disponível e divide a lista em equipes. Bosses elegíveis são tratados antes dos summons normais, sem inimigos comuns adicionais.
- Banda, fallback e IDs inválidos já têm teste puro. Estágio/região, orçamento de força coletiva, distribuição por seed dentro de Service e cenários de capacity extrema seguem pendentes. A contagem depende do espaço disponível; isso é distinto da escolha de espécies do pool.

## Fase 10 — encontros (iniciada)
- Fato confirmado no código: espécie candidata usa nível Demi-Fiend clamp 1–99, janela DSP -8/+3 e fallback para IDs válidos mais próximos; nenhuma composição de equipe afeta essa janela. `Service::randomEncounter` mantém bosses prioritários, limita capacidade e sorteia quantidade com RNG global.
- Decisão DSP: `encounterGroupSize` usa somente level do Demi-Fiend e slots livres globais. Máximo de adversários sobe 1/2/3/4 nos níveis 1/26/51/76, limitado a quatro e ao espaço global. Essa curva por faixas é aproximação DSP, não fórmula de Nocturne.
- `encounterParty` usa candidatos válidos na banda já existente (-8/+3), seleciona com RNG bounded injetado e limita soma dos níveis inimigos a `DF level × quantidade solicitada`. Se a lista esparsa não admite o budget, mantém o inimigo mais próximo como fallback; se o budget fica cheio no meio, retorna o grupo parcial não vazio. O helper não conhece composição, stats ou afinidades da equipe.
- Integração separa até quatro combatentes ativos da equipe A e summons inimigos da equipe B; removem-se summons parciais se o start falhar. Espécies de boss continuam excluídas do pool até `bossUnlocks`; sequências/prioridade de chefes mantêm as regras testadas existentes.
- `demon-encounter-list.md` informa áreas, variação de encontros e aparições por progresso, mas o DSP não possui localização/campanha geográfica conectada ao random encounter. Nível do Demi-Fiend e flags de boss desbloqueado são os proxies atuais; odds e thresholds precisam de simulação na F14. Validação integral final após essa integração: CTest 70/70 (2.869,85 s), roster 266/266 (2.158,45 s).

## IA
- Separar seleção de ação, validação, alvo e resolução.
- NON reportado: primeiro par condição/ações válido, pesos relativos, rejeição de candidato inválido e novo sorteio sem a posição rejeitada. Os dados completos da tabela, semântica exata dos seletores e fallback original não estão no relatório.
- Implementação DSP parcial: os scores existentes são convertidos em pesos inteiros e candidatos válidos são amostrados com o RNG injetado. Isso reduz a escolha sempre-gulosa, mas não implementa a ordenação real dos pares NON, porque esse schema/dado não está disponível.
- AISCR reportado: 14 procedimentos traduzidos, quatro chefes parciais (Baal Avatar, Ahriman, Noah e Kagutsuchi) e métricas históricas de um módulo independente. O relatório não contém fonte, catálogos, sequências, IDs ou limiares executáveis; não alegar que esses comportamentos estão integrados.
- Rota BAD, precedência, alvos e casos de teste estão mencionados no relatório, porém sem tabelas completas. Manter coberturas específicas do DSP explícitas e não transformar números resumidos em regras.
- O relatório legível e seus limites estão em [references](references/nocturne_reverse_engineering_dsp.md).

## Encontros
- Tabelas/bandas de nível por região ou fase, grupos possíveis e pesos.
- Restrições para evitar inimigos incompatíveis com o nível atual.
- Decisões específicas do DSP quando a fonte só descreve encontros do jogo original.

### Seleção DSP parcial (implementada)
- Pool de novos combatentes de encontro aleatório: níveis-base entre `max(1, Demi-Fiend level - 8)` e `min(99, Demi-Fiend level + 3)`. Caso não haja candidato, usa espécie(s) disponíveis com menor diferença absoluta.
- A política recebe só catálogo, lista global desbloqueada e nível Demi-Fiend; não lê composição de equipe. O fallback sem instância Demi-Fiend viva é nível 1.
- Faixa e fallback são decisões DSP; ainda faltam dados de região/campanha, orçamento de força coletiva e simulação de probabilidades.

## Aparições atuais de chefes DSP (fato do código/dados)
- `Service::bossEncounters` contém 58 grupos, 72 posições de aparição e 68 IDs únicos; todos têm definição individual em `catalog/characters/`. Nem todos fazem parte do elenco invocável em `catalog/demons.json`. O relatório histórico REV usa contagem diferente (67 aparições/63 espécies) e é de outra branch/inventário, não substitui esta contagem do checkout.
- Thor, Dante, Raidou Kuzunoha XIV e Bishamonten aparecem duas vezes. O progresso exige vitórias contadas por espécie/aparição em `bossWins`; as fichas atuais não definem duas formas JSON separadas. Ao montar uma aparição, `startBattle` usa a ficha comum e eleva o nível ao maior `unlockLevel` da ficha. Arena de Dante/Raidou/Thor/Bishamonten alterna variante de apresentação com base em vitórias, mas isso não altera atributos/skills de combate.
- `battle-boss-progression` verifica a ordem/IDs das aparições; a policy nova separa vitals de Thor/Dante onde ENC fornece dados, sem afirmar perfil completo para os demais.


## Fase 11 — compêndio, derrota, revive e saves (contrato corrigido; validação integral pendente)
- Fato do código: `DemonManager::json` suporta incluir derrotados; save do Service agora os inclui, exceto bosses temporários. `restore` preserva HP 0, level, level gains, XP, stats, tactic e propriedades já serializadas. Saves legados sem XP seguem default zero.
- Contrato DSP: uma campanha nova cria somente Demi-Fiend e só o deixa invocável no elenco; outras espécies exigem checkpoint de chefe e nível-base não superior ao Demi-Fiend, e chefes exigem unlock próprio. Instâncias derrotadas não podem ser invocadas enquanto só existirem cópias derrotadas. Demi-Fiend nunca entra no Time B e não pode ser exorcizado/revivido isoladamente.
- `DemonManager::revive` mantém o contrato para aliados derrotados: unidade conhecida, não removendo e derrotada; taxa finita positiva é limitada a 1%–100%, HP arredondado para 1..máximo, MP preservado/clampado. Demi-Fiend não usa esse caminho; sua queda restaura o checkpoint completo. Isso é política DSP, não fórmula Nocturne confirmada por guia.
- Revive de combate continua criando nova ID depois do exorcismo visual e copia level/XP/charged state/MP antes de restaurar HP pelo `reviveRate` da skill. Revive de interação cria nova instância e exige slot; copia level, XP, MP e charged state do snapshot. Morte por interação não apaga mais `levelsGained`.
- `nocturne-compendium-revival-contract` verifica save/restore e casos inválidos; integral final passou 71/71 em 2.460,34 s. `LastTest.log` confirmou `Roster rendering: 266/266 passed; failed:`.


## Fase 12 — IA comum: teste aditivo inicial
- O seletor usado por `CombatAI` amostra índices conforme pesos inteiros relativos, preserva entradas repetidas e ignora pesos não positivos. Esses são contratos observados no código DSP, não dados NON originais.
- `nocturne-non-weight-policy`: 120.000 rolls com `QRandomGenerator(0xA17)`, pesos 1:3:0 e tolerância absoluta 700 para as duas frequências positivas; teste isolado passou. Exatidão das condições NON segue bloqueada pelos catálogos não disponíveis.


## Fase 12 — IA comum (aproximação DSP concluída)
- `CombatAI::choose` mantém ordenação de candidato por score e amostra candidatos elegíveis usando pesos inteiros `clamp(score + 31, 1, 100000)` e o RNG da batalha. O conjunto de candidatos inclui ações de combate e não mistura tabelas condição/ação NON.
- A decisão considera custos, HP de ação física, MP, effect/target, status, affinities conhecidas, stage buffs, Focus, cura, cleanse, barriers, summons/revive e tactic attack/support. Pass é fallback quando não há candidato com score utilizável.
- `nocturne-non-weight-policy` exercita fronteiras e estatística de `weightedChoiceIndex` (120.000 samples, seed `0xA17`, tolerância absoluta 700) e integração de RNG, zero MP, alvo adversário e tactic attack. Build completo passou; CTest integral passou 72/72 em 2.413,65 s sem skips/omissões. `roster-rendering` confirmou 266/266 em 1.708,20 s com filtro ausente.
- NON original segue sem equivalência: pares, valores e semântica de seletores não existem no resumo disponível. D-029 assume a policy DSP como fallback, sujeito a material futuro.


## Fase 13 — estado da auditoria de IA de chefes
- Fato do relatório REV: são citados resultados parciais para Baal Avatar, Ahriman, Noah e Kagutsuchi, além de contagens de procedimentos/execuções do módulo independente. O arquivo não reproduz as sequências, os thresholds, os IDs nem os catálogos.
- Evidência comunitária: `solo-hard-boss-behavior.md` recomenda composição/preparação e descreve ações em encontros, mas não é uma matriz completa de decisão AISCR. `bestiary.md` descreve habilidades/perfis, sem sequência temporizada executável.
- Estado DSP: a IA comum atual usa a mesma `CombatAI::choose` para candidatos gerais. Não há router AISCR ou estado específico por chefe demonstrado nesta fase. Não atribuir comportamento chefe-específico à IA comum.
- F13 está em auditoria; cenários fiéis por fase e gatilho permanecem sem base executável suficiente.


## Fase 13 — fallback da IA de chefes
- Fato de catálogo: BaalAvatar, Ahriman, Noah e Kagutsuchi têm uma única ação de habilidade declarada (`physical`); nenhuma abertura ou fase por HP está codificada nessas fichas.
- Fato do runtime: não existe roteador AISCR ou scriptid reconhecido em `CombatAI`/TeamBattleController local.
- Decisão DSP: usar a mesma policy comum para fichas sem dados especiais, com validação de ação, custo e alvo; não inferir comportamento original dos nomes ou estatísticas. `nocturne-boss-ai-fallback` passou em 1/1 no Linux.
- AISCR específico segue indisponível sem sequências e catálogos do módulo externo, então nenhum comportamento por fase é alegado.


## Fase 14 — medidas de balanceamento DSP
- `nocturne-campaign-balance` usa seeds fixas e combate real do core, não um modelo numérico separado. Em 32 duelos idênticos de 4v4, o lado com +10 de speed alterna; observou 16 vitórias de cada lado e média de 25 ações. Isso mede paridade desse fixture, não odds globais nem percepção de dificuldade.
- O micropercurso usa Demi-Fiend, Jack Frost e Pixie em oito seeds, contra Pixie/Preta/Kodama/Shikigami, um oponente por encontro conforme a faixa inicial da policy. As oito sequências de quatro combates completaram; média de 3 ações por encontro. Não há recuperação entre os encontros.
- Stats/custos de JSON ficam sem alteração, pois a amostra não encontrou falha. Evidência limitada ao catálogo e à composição informados; campanha completa e level 99 não foram simulados.


## Correção de campanha/protagonista (2026-12-23)
- Decisão explícita do usuário: Demi-Fiend é obrigatório no Time A, nunca pode ser adversário, campanha nova começa apenas com ele, e sua derrota perde o progresso posterior ao último chefe vencido. Isso substitui o contrato anterior de preservar o progresso do protagonista após derrota.
- Implementação DSP: a lista de summons é somente Demi-Fiend antes do primeiro checkpoint; depois disso, espécies não-chefe exigem nível-base `<=` ao nível atual do protagonista; chefes seguem `bossUnlocks`. O pool de encontros é separado do pool de summons do jogador e exclui Demi-Fiend.
- Snapshot de checkpoint persiste roster vivo e estado de bosses. Vitória de chefe atualiza-o; derrota do protagonista restaura-o, removendo unidades/progresso posteriores. Saves sem checkpoint e sem protagonista são inicializados com Demi-Fiend base; saves legados com protagonista vivo recebem checkpoint de migração no estado atual.
- `nocturne-campaign-protagonist` cobre elenco inicial, bloqueio da ficha nível 44, proibição de duplicar/exorcizar/atribuir Demi-Fiend ao Time B, correção de lado do combate e rollback de XP/roster/estado de chefes. A regra de nível-base é decisão DSP, não fórmula de Nocturne confirmada por guia.
- Validação após a correção: campanha limpa cria apenas Demi-Fiend; `Service::startBattle` o move para o Time A e remove-o do Time B; a derrota restaura roster e progressão serializados no checkpoint. Os cenários de benchmark controlado usam uma exceção explícita separada, sem mudar o runtime normal.
- Ao restaurar o snapshot, coordenadas são limitadas ao desktop atual e a janela compartilhada invalida o cache da última posição nativa solicitada. Isso evita que o `DemonManager` e a janela visual mantenham posições divergentes; o callback de arrasto continua atualizando ambos.
## Requisitos corretivos reabertos — análise ainda não implementada

- **Evidência de guia:** `demon-encounter-list.md` lista áreas e ordem de progressão; seção Game Basics (L57–110) registra relações de HP/MP, dano físico, variação, precisão, stat points e thresholds qualitativos/quantitativos de XP do inimigo em relação ao Demi-Fiend. Isso precisa substituir ou justificar explicitamente as políticas DSP atuais, sem tratá-las como fórmula original.
- **Evidência de guia:** ENC L3280–3304 fornece múltiplas habilidades e vitals por fase para Ahriman, Noah, Baal Avatar e Kagutsuchi, além de Flauros Hallel/Ose Hallel. O perfil atual genérico/`physical` não satisfaz a reconstrução; sequências exatas AISCR não são necessárias para implementar os kits e uma política de fase fundamentada no guia.
- **Fato do checkout:** política de encontro existente usa principalmente level (`SimulationPolicies.cpp`), enquanto `catalog/demons.json` e `catalog/characters` incluem os 15 IDs que o usuário mandou remover. É necessário adicionar elegibilidade por etapa e filtrar saves/checkpoints obsoletos.
- **Regra do usuário:** crossover é conteúdo adicional e adaptável; dados originais do Nocturne não serão reescalados para acomodá-lo.
- **Regra do usuário:** `ProtagonistMosca` é preservado como asset/modelo auxiliar; não é personagem independente. A associação de transformação ainda precisa de evidência local.
- **Regra do usuário:** efeitos elétricos devem atingir o tronco e alternar temporariamente o alvo entre cor original e branco. A qualidade só será declarada recuperada após comparação com histórico e capturas temporais reais.
- Veja a matriz [CORRECTIVE_TRACEABILITY.md](CORRECTIVE_TRACEABILITY.md) para itens/referências/estado. Não considerar os pontos acima como implementação.

## Elenco após remoção corretiva (2026-12-23)
- Foram removidas apenas as quinze fichas solicitadas. O loader usa `catalogRole: auxiliary` para `ProtagonistMosca`: a definição fica consultável pelo renderer, mas não entra em `ids()`, `json()`, summons, compêndio nem pools que usem IDs elegíveis. O asset GLB continua presente.
- Contagem observada: 251 arquivos JSON de personagem; 250 elegíveis para combate. O manifesto de importação tem 80 entradas e não representa a contagem completa do catálogo runtime.
- Saves/checkpoints legados com IDs removidos, inexistentes ou auxiliares são filtrados durante restore; membros válidos preservam os dados. Não existe migração que reintroduza IDs aposentados.
- A campanha por etapas ainda não foi reconstruída nesta fase; elegibilidade correta não determina por si só a progressão regional ou dificuldade dos encontros.

## Progressão regional de encontros corretiva (Fase C, 2026-12-23)
- **Dado de guia (ENC A05):** encontros comuns aparecem sob regiões/visitas ordenadas; algumas áreas e encontros dependem de eventos, revisitas e rotas opcionais. O guia não oferece uma sequência linear DSP nem probabilidades completas por sala.
- **Decisão DSP:** o arquivo externo `catalog/nocturne-encounter-stages.json` mapeia as espécies Nocturne elegíveis em oito etapas lógicas. O estágio é filtro primário; o nível do Demi-Fiend e o orçamento coletivo existentes operam dentro do pool. O nível do jogador não abre sozinho uma região posterior.
- **Persistência:** o marco de chefe atualiza `campaignStage` no checkpoint. A restauração reverte também o estágio; checkpoint legado usa a tabela de chefes reconhecidos, e um save sem marco começa em estágio 0. Crossovers, chefes não mapeados e `ProtagonistMosca` não avançam nem entram em pools Nocturne comuns.
- **Limite:** os oito capítulos agregam áreas e visitas descritas em A05. Não simulam salas, odds de follow-up, eventos de exploração, recrutamento/fusão ou todas as rotas opcionais; isto é adaptação do DSP, não reprodução exata. Espécies Nocturne ausentes no catálogo importado não são inventadas.

### Resultado do portão C
- Fato observado: build completo passou; CTest integral final passou 77/77 sem omissões em 2.611,82 s; `LastTest.log` reportou `Roster rendering: 250/250 passed`. Uma integral anterior teve duas falhas de apresentação/item que passaram isoladas e em cinco repetições; a integral seguinte passou sem alterações em teste/código de item.
- O CTest comprova os contratos automatizados regionais/checkpoint, não prova conclusão integral da campanha nem fidelidade exata de odds e salas. As fases D–L permanecem abertas.
- Retificação da matriz C após conferir A05: Shikigami e Hua Po aparecem em formações internas do Hospital antes de Forneus e, portanto, pertencem ao estágio 0; no primeiro nível o filtro de level pode escolher apenas parte dos candidatos do mesmo estágio. Validação integral final posterior: 77/77; roster 250/250.

## Fase D corretiva — perfis crossover e papéis (em validação)
- O inventário local conta 55 combatants sem `nocturneSource`; esse campo sozinho não identifica origem. `Alice` permanece sem etapa porque o nome/perfil aponta para conteúdo Nocturne, mas as referências disponíveis não sustentam sua ficha ou aparição. Ela não foi silenciosamente chamada de crossover.
- Quarenta e nove perfis sem marcador foram classificados como encontros crossover DSP em capítulos 1–7; cinco (Cyberdemon, EnderDragon, Herobrine, MasterHand, SpiderMastermind) têm papel de chefe separado. A etapa 0 permanece reservada aos quatro IDs do Hospital definidos pela matriz Nocturne.
- Etapas crossover consideram `minLevel`/nível-base e deslocam para capítulo posterior os perfis com HP-base >=600. Isso é política de colocação DSP; não afirma equivalência de poder canônica. Stats, affinities, custos e kits existentes não foram alterados.
- O loader rejeita perfil ausente, duplicado, auxiliar, com `nocturneSource` ou com role incompatível quando os arquivos de campanha individuais estão presentes. Chefes e a entrada ambígua ficam sem stage, portanto o seletor de encontros comuns os exclui.
- Validação final D e inspeção de cada perfil ainda pendentes.
