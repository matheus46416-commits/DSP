# Mecânicas-alvo e contratos auditados

Este documento separa o comportamento observado do código dos contratos ainda pendentes. Não afirma números originais de Nocturne sem evidência documental.

## IA comum e VFX (estado corretivo atual, 2026-12-24)
- **IA comum (fato do código DSP):** `CombatAI::choose` avalia ações alcançáveis por HP/MP, custo HP, condição, estágios, afinidade conhecida, foco, alvo, efeito e tática; ações elegíveis são amostradas por score relativo com RNG do encontro. Actor inválido retorna `pass`. A cobertura real inclui ator no lado inimigo, recursos insuficientes, tática de ataque e cura em HP crítico. Isso não implementa a ordem de pares NON, pois as tabelas/seletores executáveis não existem no relatório local.
- **Raio (fato do código DSP):** aproximação desenhada pela tela compartilhada agora é repetida após a imagem do alvo, limitada à máscara visual do corpo, levando o impacto até a silhueta. Um flash branco local de 36 ms alterna dentro de uma janela curta de impacto; a aparência volta ao render normal quando a policy termina. A captura real cobre Pixie 3D e Mario 2D; a policy de baixo nível cobre pulso ligado/desligado, restauração e strikes múltiplos.
- A duração, frequência e opacidade do flash são parâmetros de apresentação DSP, não dados de Nocturne.

## Estado do código (fato confirmado no checkout)
- Catálogo de produção: arquivos individuais `catalog/characters/*.json`; `catalog/demons.json` é manifesto/import histórico. `DemonCatalog::load` valida os campos e `skillDetails`; os dados compilados incluem níveis, unlocks, afinidades, regras elementais e detalhes de habilidades.
- Auditoria estática anterior à correção do protagonista em 266 definições individuais: stats base HP 18–40000, SP 9–32767, STR/MAG/VIT/AGI/LUK 1–42 (intervalo real observado; contrato do loader aceita HP/SP até 100000 e os cinco atributos até 99). A ficha local de Demi-Fiend foi então corrigida para 30 HP/12 MP; demais faixas do catálogo não mudaram. Afinidades presentes usam `weak`, `resist`, `null`, `repel` e `drain`; ausência significa normal. Skills usam alvos `enemy/enemies/ally/allies/self/random` e efeitos variados, inclusive extensões DSP.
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
- Fase corretiva G (concluída no escopo coberto): passivas desbloqueadas Anti/Void/Drain/Repel alimentam affinity antes de barrier, ward e Pierce. O modelo categórico representa Anti como `resist`, Void como `null`, e os dois tiers como `drain`/`repel`; é adaptação DSP. Foram habilitadas 54 declarações em 46 perfis sobreviventes. Kaja/Nda têm contadores separados; stages positivos usam +25%, negativos −12,5%, com cap 4 e composição multiplicativa em ataque/magia/defesa. Precisão/evasão aplicam a razão desses fatores à chance DSP e conservam o clamp. Status escolhe a regra mais forte entre estado específico, grupo mind/nerve e ailments geral; null/drain bloqueiam com penalty, repel devolve ao emissor. Valores/casos sustentados e aproximações estão em D-059–061 e SOURCES. CTest integral exceto `roster-rendering` passou nos 77 outros casos; o roster foi omitido por pedido explícito do usuário.
- Press Turn (fato do código): start entrega um ícone cheio por membro ativo. Normal consome um (meio primeiro); Penalty consome dois; Bonus converte cheio em meio, ou consome o meio que restou; Pass converte cheio em meio apenas sem meio existente, caso contrário consome meio; EndPhase limpa ambos. Quando vários alvos/hits produzem outcomes, o enum atual escolhe o outcome mais severo (`Normal < Pass < Bonus < Penalty < EndPhase`). `combinePressOutcomes` torna essa agregação explícita. Reflexão termina a fase, Null/Drain/miss aplicam penalty, weakness/critical dão bonus. O material local cita uso de Press Turns, mas não confirma cada transição/precedência exata; a tabela detalhada é a regra DSP preservada.
- Fase 6 histórica: o primeiro incremento usava `1 + .15 × stage`; a Fase corretiva G substitui esse fator após confronto direto com os guias. Stages positivos e negativos agora são contadores independentes, ambos limitados a quatro. Kaja aplica +25% por estágio; Nda aplica −12,5% por estágio. Para dano e defesa os fatores se compõem multiplicativamente. A combinação com 4 positivos e 4 negativos dá 1,0, coerente com o exemplo qualitativo do guia; isso continua aproximação matemática do DSP porque o guia diz que não sabe como a matemática é resolvida.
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
- **Demi-Fiend, correção solicitada pelo usuário:** nível 1 começa em 30 HP/12 MP, com VIT 4 e MAG 3. ENC documenta `HP máximo = 6 × (nível + VIT)` e `MP máximo = 3 × (nível + MAG)`; a policy protagonista já usa essas fórmulas, agora com base coerente. A cada nível continua 1 ponto DSP automático no ciclo STR/VIT/MAG/AGI/LUK, porque DSP não tem alocação de Magatama/atributos. Resultados determinísticos: L2 36/15; L3 48/18; L4 54/24. Essa sequência depende do ciclo de alocação DSP, não é apresentada como build original obrigatório.
- Cobertura adicionada: limiares 10/13 e 5/9, fronteiras de 5/6/11/12 níveis, XP chefe sem multiplicador, arredondamento, curva por default level, extremos/cap, stat point/favorito/cap, Watchful ativo/inativo/derrotado e persistência `playerOwned`. Balanceamento de campanha segue pendente na Fase L.

## Progressão
- XP por combate para protagonista e demônios.
- Curva de nível e requisitos para o próximo nível.
- Aprendizado de habilidades e substituição quando não há espaço.
- Relação entre nível do protagonista, XP recebido e elegibilidade de encontros.

### Registro de inimigos comuns no compêndio — Fase L
- Ao vencer uma batalha comum, cada espécie inimiga efetivamente derrotada e elegível para combate é registrada em `commonEnemyUnlocks`, lista persistida separada de `bossUnlocks`. Derrota/empate não registram; registros repetidos são idempotentes.
- A espécie registrada passa a estar disponível no catálogo, mas continua sujeita ao gate de nível do Demi-Fiend. Chefes e modelos auxiliares não entram nessa lista. Cópias inimigas derrotadas não são confundidas com summons do jogador derrotados, que seguem indisponíveis até reviver.
- O progresso comum após um checkpoint é revertido ao restaurar esse checkpoint; um checkpoint de chefe posterior conserva os registros conquistados até então.
- Saves antigos com `checkpointBoss` e sem `commonEnemyUnlocks` mantêm compatibilidade com o acesso comum por nível anterior. Campanhas novas usam registros explícitos.
- A regra de desbloqueio por derrota é requisito do DSP solicitado pelo usuário, não um fato atribuído aos guias de Nocturne.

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
- Stages de ataque, defesa, precisão e magia são compartilhados pelo time; evasão e defesa pessoal são separados por instância. Bônus e penalidades usam contadores independentes de 0..4; a projeção líquida continua sendo exposta ao HUD. Para ataque, magia e defesa, os fatores positivos (25% por estágio) e negativos (12,5% por estágio) são multiplicados entre si. Precisão/evasão aplicam a razão entre os fatores do atacante e do defensor à chance DSP de base, depois limites 25..99. O coeficiente de stages vem do guia; converter stat de precisão/evasão em chance de acerto é aproximação DSP, pois o material local não dá a equação exata dessas stats.
- Stages acumulam até o cap, não têm timer de turnos nos dados atuais e são limpos por Dekaja/Dekunda ou pelo reset do encontro. Taunt inclui o aumento de ataque inimigo configurado pelo campo `provoke`.
- Condições duram turnos. A ação completa do portador ocorre antes do decremento; estados que bloqueiam a ação também o fazem no último turno e poison aplica o tick antes de expirar. Poison/sleep usam 3–9 turnos do RNG injetado; absence=2, curse/berserk=3, panic/charm=2, stone não expira por timer e os demais duram um turno, salvo duração própria de item.
- Reaplicação substitui/refresca o estado único ativo. Resistência/imunidade considera affinity específica, grupo mind/nerve e passiva `pulso de ferro`; `cleanse` usa sua lista `statuses`. Estados/stages pertencem ao controlador e `start` limpa o estado do encontro anterior.
- Itens de stage usam o mesmo cap saturado; itens de condição respeitam escopo e duração próprios.

## Contrato inicial da Fase 7
- O runtime valida `skillDetails.effect` contra handlers conhecidos. O campo `nocturneUnsupported` somente pode aparecer em `effect: passive`; uma ativa com essa marca é rejeitada com erro, para não expor ao jogador uma ação sem implementação.
- Auditoria observada: 266 arquivos de personagem, 1.785 detalhes e 419 flags `nocturneUnsupported`, todos em passivas. Isso descreve o catálogo local, não cobertura de todas as rotas ou comportamento de Nocturne.

## Fase corretiva F iniciada — passivas
- Após remoção dos 15 IDs, os 250 perfis independentes restantes tinham 419 campos `nocturneUnsupported`, em 115 nomes distintos, todos `effect: passive`. Watchful e Life Aid estavam marcadas apesar dos handlers.
- Removido o marcador em quatro fichas com Watchful (Beelzebub, KoppaTengu, Horus, Pulukishi) e cinco com Life Aid (Dakini, Baihu, Zhuque, AraMitama, Angel). Restam 339 marcadores em 102 nomes após marcar como não suportadas as dez declarações de Bright/Dark Might sem estado Kagutsuchi e habilitar Might nos oito perfis restantes.
- Watchful concede metade da XP à reserva elegível; Life Aid cura HP após vitória. Para Life Aid, a descrição guia confirma cura de HP após batalha, mas não dá percentual; DSP preserva seu valor existente de 10%, identificado como decisão local. O teste `nocturne-skill-contract` confere metadados no catálogo real; `core` exercita o heal após vitória.
- As outras 113 passivas marcadas seguem fora de execução até cada efeito e contexto serem auditados contra fontes; não assumir que a lista histórica continua relevante para todas as fichas sem verificar.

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
- Contagem reconciliada no checkout: `Service::bossEncounters` contém 60 formações (7 com mais de um combatente), 76 posições de combatente e 67 IDs distintos. `Service::bossSpecies` acrescenta o evento de sighting de Herobrine: total efetivo de 61 definições de encontro, 77 posições e 68 espécies distintas. A contagem antiga 58/72/68 correspondia ao código de `85408f3` (57 formações + Herobrine, 71 posições + Herobrine, 67 IDs + Herobrine). Não houve remoções: `f5eef92` acrescentou três aparições individuais das Moirae antes do grupo e dois slots Kaiwan ao ampliar Kaiwan de 1 para 3; daí +3 formações e +5 posições, com espécies distintas inalteradas. O relatório 76/67 contou posições como “aparições”; a matriz atual contava formações e omitia o evento Herobrine no título. Ver `BOSS_PROGRESSION.md` para a lista completa e critérios. O runtime não possui flag de opcionalidade; os 4 crossovers após Kagutsuchi e Herobrine são 5 encontros fora da rota até o chefe final. Alguns Fiends opcionais do guia estão misturados na sequência gateada e isso permanece uma divergência para corrigir sem excluir conteúdo.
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

### Fase I corretiva — início de auditoria do ator inimigo
- O caminho comum `CombatAI::choose` recebe o lado do ator a partir do controlador; a avaliação de candidatos usa aliados/inimigos relativos ao lado, consulta recursos e conhecimento de afinidades e retorna escolhas sujeitas ao repertório do ator.
- Chamada com ator ausente ou fora dos dois times retorna `pass` direcionado ao próprio ID; é um fallback defensivo DSP e não uma ação do NON original.
- Teste aditivo `nocturne-non-weight-policy` cria Pixie no lado inimigo, executa a escolha com RNG fixo e exige ação não-pass, alvo no Demi-Fiend adversário e habilidade desbloqueada na ficha de Pixie. É fato do código DSP, não reprodução do NON.
- A fonte REV descreve apenas conceitualmente seleção por primeiro par válido e pesos relativos. Não há tabela/pares NON utilizáveis no repositório; a policy comum não será chamada de comportamento Nocturne confirmado.

### Fase J corretiva — integração visual inicial da forma auxiliar
- `Service::syncWindows` consulta `TeamBattleController::battleForm(id)`. Quando a forma está ativa, troca a aparência renderizada por `ProtagonistMosca`; ao expirar, o fluxo volta a usar `DemonInstance::species`. A instância de combate não muda de espécie.
- `ProtagonistMosca.targetHeightPx` foi reduzido de 132 para 48, limite inferior aceito pelo schema. Pixie permanece em 72. Esses números são alvo de renderização DSP; uma captura comparativa com GLB é necessária para confirmar a altura efetiva.
- O teste visual `rendering-smoke` passou a comparar a altura alfa dos dois modelos. Não pôde rodar: sem display X, offscreen terminou com `QOpenGLWidget: Failed to create context` e segfault. Não declarar escala validada.
- O teste de asset Python verifica classificação auxiliar e alvo 48<72, passou 5/5; CTest `nocturne-visual-assets` passou 1/1. Esses testes não substituem a comparação de bounds renderizados.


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
## Auditoria corretiva — fotografia inicial anterior às implementações abaixo

Os pontos a seguir registravam divergências confirmadas no começo da reabertura corretiva. Não descrevem por si só o estado atual; verifique as seções de cada fase abaixo.

- **Evidência de guia:** `demon-encounter-list.md` lista áreas e ordem de progressão; seção Game Basics (L57–110) registra relações de HP/MP, dano físico, variação, precisão, stat points e thresholds qualitativos/quantitativos de XP do inimigo em relação ao Demi-Fiend. Isso precisa substituir ou justificar explicitamente as políticas DSP atuais, sem tratá-las como fórmula original.
- **Evidência de guia:** ENC L3280–3304 fornece múltiplas habilidades e vitals por fase para Ahriman, Noah, Baal Avatar e Kagutsuchi, além de Flauros Hallel/Ose Hallel. O perfil atual genérico/`physical` não satisfaz a reconstrução; sequências exatas AISCR não são necessárias para implementar os kits e uma política de fase fundamentada no guia.
- **Fato do checkout:** política de encontro existente usa principalmente level (`SimulationPolicies.cpp`), enquanto `catalog/demons.json` e `catalog/characters` incluem os 15 IDs que o usuário mandou remover. É necessário adicionar elegibilidade por etapa e filtrar saves/checkpoints obsoletos.
- **Regra do usuário:** crossover é conteúdo adicional e adaptável; dados originais do Nocturne não serão reescalados para acomodá-lo.
- **Regra do usuário:** `ProtagonistMosca` permanece como modelo auxiliar do protagonista. A classificação em catálogo e o efeito Fly do motor estão documentados. A transformação renderizada é validada na Fase J.
- **Regra do usuário:** efeitos elétricos devem atingir o tronco e alternar temporariamente o alvo entre cor original e branco. A qualidade só será declarada recuperada após comparação com histórico e capturas temporais reais.
- Veja a matriz [CORRECTIVE_TRACEABILITY.md](CORRECTIVE_TRACEABILITY.md) para itens/referências/estado. Não considerar os pontos acima como implementação.

## Fase H corretiva — primeiro incremento de kits e transições
- **Dado de guia (ENC L3280–3305):** a tabela lista vitals e ataques em duas fases para Ahriman, Noah e Kagutsuchi, e ataques/vitals para Baal Avatar, Flauros Hallel e Ose Hallel. Os outros chefes aparecem em tabelas próximas e precisam de auditoria individual.
- **Código confirmado:** os seis perfis agora declaram ações ativas do catálogo em vez de depender apenas de `physical`. Ahriman, Noah e Kagutsuchi iniciam com os vitals da fase 1; uma derrota letal durante `bossEncounter` restaura os vitals da fase 2 e preserva a luta. Metadados `bossPhase: 1` restringem Megidolaon/Dekunda/Dekaja do Ahriman e Dekunda/Dekaja de Noah até a transição.
- **Aproximação DSP:** potência/custos das magias reaproveitam detalhes executáveis de skills homônimas de fichas existentes do catálogo; o guia de encontros fornece nomes e alguns vitals, não os parâmetros usados pelo runtime DSP. Não chamar esses custos/potências de fórmula original.
- **Dados especiais disponíveis:** `catalog/nocturne-source.json` nomeia Beast Eye/Dragon Eye como ganho de 2/4 meio-ícones e Hell's Call como instant kill Almighty de um alvo. Esses três agora possuem handlers do DSP e testes. Tentacle está registrado como físico/AoE com custo 30, potência 60, precisão 70 e crítico 30; Apocalypse como Almighty/AoE, custo 20 e potência 68; Vast Light e Infinite Light como Almighty/AoE, potência 75/200. O mapa para potência DSP usa fator 0,03, então 1,8/2,04/2,25/6,0 são decisões DSP, não fórmula Nocturne confirmada.
- **Limites das fontes:** `skillData` descreve Fly para Bael's Bane, alteração de resistências para Aurora e avanço para Phase Shift. Não documenta a duração da forma, o ciclo de Aurora nem a cadência dos ataques de luz de Kagutsuchi. Domination aparece na tabela de encontros sem definição correspondente em `skillData`. As regras adotadas estão registradas nos incrementos abaixo.
- **Noah:** ENC L1639–1641 registra a restrição de usar magia de um elemento por round, sem descrever a sequência. O DSP restringe, por ciclo, magias elementais de fogo/gelo/eletricidade/força; ataques físicos, Almighty e suporte ficam fora da restrição. A ordem começa por fogo e gira `fogo → gelo → eletricidade → força`, uma sequência DSP explicitamente aproximada, não confirmada pelo guia.
- `nocturne-boss-catalog` cobre presença de kits ativos, vitals de fase e a transição real do Ahriman no controlador. A reconstrução integral de todos os chefes e as políticas de fase adicionais seguem abertas.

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

### Passivas Might (Fase F, em andamento)
- `Might` aumenta chance de crítico apenas no ataque físico básico. O guia confirma escopo e direção, não percentual; +5 pontos percentuais é aproximação DSP e a soma final é limitada a 100%.
- A implementação anterior usava `phase_ % 8` (contador Press Turn) para simular Dark/Bright Kagutsuchi. Isso não representa fase lunar. As duas passivas ficam explicitamente marcadas não suportadas até existir estado Kagutsuchi no DSP; a fase do Press Turn não é reutilizada como substituto.
- Cobertura aditiva verifica os oito perfis Might e os dez perfis Bright/Dark Might no catálogo ativo; policy pura cobre gating e valor DSP. Fase F foi fechada com os limites pendentes no inventário; Bright/Dark Might seguem marcadas porque Kagutsuchi não existe no estado de batalha DSP.

### Boosts elementais e máximos HP/MP (Fase F, implementados)
- Fire/Ice/Elec/Force Boost aplicam ×1,5 ao `power` de ações cuja propriedade de elemento coincide. O guia PROTAG L537–541 confirma +50%; não afeta elementos diferentes, skill bloqueada nem resolução de afinidade/Press Turn. 24 declarações foram habilitadas.
- Life Bonus/Gain/Surge e Mana Bonus/Gain/Surge alteram os máximos em 10/20/30%. Na ocorrência de tiers cumulativos, apenas o maior nível liberado é aplicado; isso segue o texto do guia de substituir Bonus por Gain/Surge. Arredondamento DSP é ao inteiro mais próximo e saturado para `int`; o HP/MP atual aumenta pela diferença de máximo ao subir de nível/desbloquear. 32 declarações foram habilitadas.
- Policies puras cobrem elemento incompatível/bloqueado, todos os quatro boosts, tier mais forte, arredondamento de base ímpar e saturação. Um fixture de progressão confere recálculo de HP/MP no unlock. Rodada integral anterior (antes deste segundo incremento) 78/78 não valida estas mudanças novas; build/alvos e nova integral continuam pendentes.
- Catálogo: 24 declarações de Element Boost e 32 declarações de tiers HP/MP agora não carregam `nocturneUnsupported`. Inventário completo atualizado: 356 flags em 104 nomes (reduziu dos 411/114 medidos após Might; houve +1 por marcar corretamente Bright Might em Pale Rider, que também tem Dark Might).

### Endure e Attack All (Fase F, implementados)
- Endure intercepta dano letal de uma instância viva com skill liberada, deixa 1 HP e é consumido uma vez por encontro; o estado usado é limpo em novo combate. Death skills também passam pelo mesmo caminho `hitPoints`. A fonte SKILL define 1 HP/uma vez por luta; persistência entre encontros não é requerida.
- Attack All muda o ataque físico básico para scope `enemies`; skills físicas selecionadas mantêm seu alvo. O guia descreve ataque normal contra todos. Nove perfis Endure e oito Attack All foram habilitados; faltam integração de testes e portão completo deste incremento.

- Mana Aid agora restaura 10% do MP máximo após vitória, usando a mesma decisão DSP e truncamento já existente para Life Aid. Victory Cry mantém precedência e restaura HP/MP integralmente; Life Aid e Mana Aid, sem Victory Cry, são aplicadas independentemente quando ambas estão liberadas. O guia confirma que ambas recuperam o recurso após batalha, mas não o percentual. Sete declarações Mana Aid foram habilitadas.

### Counter, Retaliate e Avenge (Fase F, implementados)
- Counterattacks só respondem a dano físico que atingiu o defensor e ele sobreviveu; rolam 50% por acerto físico. Se vários níveis estiverem liberados, escolhe-se Avenge (×2), depois Retaliate (×1,5), depois Counter (×1). O dano usa ataque/defesa, stage e afinidade física, não consome Press Turn e não rola uma segunda chance de acerto. 21 declarações foram habilitadas. Chance/tier e integração controller ainda precisam validar.

### Habilidades especiais adicionalmente habilitadas (Fase F)
- Thunderclap foi convertido em ataque ativo de luz/Expel, alvo único, 50% do HP atual; PROTAG L160–174 sustenta elemento, porcentagem e seleção. Precisão 85 é aproximação DSP para “high chance”; o guia não fornece uma taxa numérica. Se a afinidade bloquear luz, o caminho comum de afinidade ainda pode bloquear o ataque, uma limitação a reexaminar na Fase G.
- Recarmdra foi convertido em cura total de HP/MP dos aliados vivos e sacrifício do usuário. SKILL L888–892 sustenta custo de 1 HP, efeito e escopo; os dados usam a regra já suportada `sacrifice` do combate e nenhum valor numérico adicional.
- O contrato de catálogo verifica as seis fichas Thunderclap e as quatro fichas Recarmdra ativas; `core` exercita Recarmdra no controlador real. A contagem observada caiu para 253 marcadores em 80 IDs distintos.
- Restantes marcadores são auditados por função: afinidades passivas são encaminhadas à Fase G; navegação/exploração e negociação dependem de subsistemas de campo que o DSP não possui; habilidades de chefe/estado especial sem descrição suficiente permanecem exceções explícitas. Veja `PASSIVE_SKILL_AUDIT.md`; contagem não equivale a cobertura funcional.

### Fase H corretiva — vitais por chefe/aparição
- Fato do guia: ENC L2620–3305 contém HP/MP de chefes por região, inclusive sequências distintas para Thor, Dante, Raidou e Bishamonten, as duas versões das irmãs Moirae, chefes Hallel e os finais. A policy `bossAppearanceVitals` usa esses valores quando a arena real seleciona o perfil e seu ordinal de `bossWins` está coberto.
- Fato de código: `Service::startBattle` calcula os vitais efetivos do chefe antes de `TeamBattleController::start`; a policy de aparição precede o valor base da ficha. Três chefes de duas fases (Ahriman, Noah e Kagutsuchi) continuam em `bossPhaseVitals` e fazem a transição letal no próprio combate.
- Limite: `bossWins` não representa todas as visitas regionais e a policy não injeta habilidades/AI. Os valores de uma linha por perfil não confirmam levels/stats completos, seleção de ação nem habilidades. Baal Avatar/Flauros Hallel/Ose Hallel ainda precisam de kit runtime completo.
- ENC L2600 observa que chefes normalmente têm dois Press Turn icons. O runtime agora dá mínimo dois ao lado de chefe a cada fase; em grupos mantém quantidade maior já dada pelo número de membros. Esta é uma aproximação do “usually” para batalhas DSP sem parser de press-turn original; grupos/crossovers permanecem sujeitos às regras Press Turn compartilhadas.

### Death Flies — Beelzebub F (Fase H, incremento)
- Somente a aparição de chefe Beelzebub recebe `death flies` no início da batalha. A ação afeta todos os inimigos, usa o caminho de instant death já implementado e consulta a afinidade `death`/Dark de cada alvo. A ficha comum de compêndio não ganha essa ação.
- A integração reaproveita o controlador de combate e seus resultados de Press Turn por alvo. `baseAccuracy: 90` foi extraído da entrada local `skillData`; `chance: 100` representa efeito letal quando a rolagem de acerto passa. O custo zero é convenção de chefe DSP enquanto a fonte consultada não especifica custo.
- Isso implementa a função documentada de Death Flies, sem alegar fidelidade a toda condição de seleção da IA original.
- O mesmo kit de chefe acrescenta Dekunda, Dekaja, Focus, Mazanma, Mazionga e Mazandyne; Maziodyne e Megidolaon já vêm da ficha Beelzebub desbloqueada no nível do perfil. Os detalhes comuns das magias vêm de fichas DSP homônimas (costs/potências DSP), não da tabela ENC. Essas sete ações extras ficam na policy de aparição e não são gravadas no perfil reutilizável.
- Metatron: Dekunda e Dekaja constam no encontro do guia, mas não estavam desbloqueadas na ficha compartilhada. A policy agora as injeta só em bossEncounter; a ficha continua preservada. Seus outros ataques listados pelo guia já existiam no perfil, e a seleção continua sob a IA comum DSP.
- Pale Rider: a aparição do chefe ganha Dragon Eye (quatro meio-ícones) e Call Evil, que invoca Loa. O handler comum de summon limita aliados às vagas disponíveis. A quantidade configurada é dois Loa, aproximação DSP; o guia local mostra subordinados Loa e o registro `skillData` declara a espécie, mas não fixa claramente a quantidade.
- Black Frost: o perfil compartilhado já cobria Mamudoon, Mabufudyne, Berserk e Diarama da tabela de chefe; a policy injeta Bufudyne apenas na aparição boss. Potência/custo/efeito de freeze usam dados da skill homônima existente no catálogo, não valores originais inferidos da tabela de nomes.
- Thor: `Service::startBattle` agora passa o ordinal de vitória anterior ao controller junto com os vitals. A aparição inicial recebe o kit de ENC com Mazio/Zionga/Mazionga/Diarama e cleanses; a posterior recebe Dragon Eye, buffs, Bolt Storm e ataques listados nessa tabela. Os detalhes de potência/custo para ações comuns seguem fichas DSP homônimas; não são apresentados como números confirmados do Nocturne.
- Daisoujou recebe Startle (três meio-ícones) junto do kit que já tinha; Mother Harlot recebe Dragon Eye e usa vitals 5000/2000 da tabela. Os detalhes de Stare/Dragon Eye seguem `skillData`; ataques que já existiam continuam com dados DSP.
- Forneus recebe Bufu/Mabufu na aparição de chefe; Icy Death continua pendente porque as fontes locais dão o nome e tipo gelo/Freeze, mas não fecham se o resultado é status de congelamento ou morte instantânea no runtime. Nenhuma mecânica de morte foi inferida.

### Perfis adicionais de chefes (H, 2026-12-24)
- Ose, Hell Biker e Mizuchi recebem ações da aparição documentadas em ENC L2798 e L2826–2830 por policy isolada do perfil invocável. Os handlers reutilizam tipos de efeito do motor (dano, stage, barreira, limpeza e Press Turn). Potências/custos são aproximações de catálogo DSP quando a linha da fonte não quantifica esses parâmetros.
- `Mirage` de Mizuchi segue sem efeito implementado porque a referência disponível não define sua semântica de batalha. Omiti-lo da policy não afirma que a habilidade inexiste no jogo original.
- O incremento H seguinte cobre ações de Surt (Beast Eye, Dekunda, Hell Thrust), Mada (Beast Eye), Mot (Avenge como passiva de contra-ataque) e Mitra (Dragon Eye/Holy Wrath). Holy Wrath reutiliza o contrato existente de luz que remove 50% do HP atual; custos/ícones permanecem dados DSP. Mot usa a policy de boss sem mudar sua ficha comum.
- White Rider e Red Rider expõem ações de summon no encontro: Summon Angel cria Virtue e Summon Soldier cria Power. A associação usa os acompanhantes da linha do encontro e é decisão DSP documentada; não muda o catálogo invocável.
- Correção baseada no JSON local: Icy Death é dano de gelo com Freeze secundário e Mirage é Panic em todos os inimigos (skillData L14184–14219). A policy de chefe usa 20% de Freeze para Icy Death e 30% Panic para Mirage como parâmetros DSP; não interpreta nenhuma como morte instantânea.
- A aparição de Matador recebe Beast Eye (dois half-icons, contrato DSP existente), conforme sua linha de chefe; o perfil de compêndio permanece inalterado.
- Noah: Aurora normaliza por três ações as fraquezas elementais Fire/Ice/Elec/Force dos aliados (aproximação DSP para “resistances shifts all allies”). Domination aplica Charm em área na fase 2 (30% de chance, escolha DSP porque a fonte local apenas lista o nome). Aurora participa do score da IA quando algum aliado tem fraqueza elementar.
- A checagem `bossPhase` agora se aplica igualmente a skills injetadas por policy e skills declaradas em JSON. O teste de Noah valida que Domination fica ausente na abertura e disponível somente após a transição real de HP para fase 2.
- Mada: Gathering é reinforcement na skillData local; a aparição convoca Pazuzu, o suporte listado no encontro (aproximação DSP). Trumpeter: Evil Melody usa morte instantânea Almighty para todos os inimigos, conforme a descrição local; a ficha comum ainda mantém seu alvo individual e só a policy de chefe amplia o alvo.
- Os Quatro Oni usam kits exclusivos de aparição para movimentos listados em ENC (Eyes, Dekunda, ataques, buffs/debuffs e Replicate). Isso mantém as fichas invocáveis e evita que o boss reutilize somente o kit reduzido do compêndio; valores numéricos ausentes permanecem DSP.
- Ahriman, Noah e Kagutsuchi são exercitados por transições reais de HP no controller; ações `bossPhase=1` ficam bloqueadas até essas mudanças.
- A fase 2 de Kagutsuchi libera Dragon Eye (4 half-icons, dado do skill handler DSP) junto a Infinite Light; ambos ficam indisponíveis antes da transição de HP.
- Bishamonten tem aparições distintas no catálogo. O ordinal 0 recebe kit de primeiro encontro; ordinal 1 recebe kit final, incluindo Dragon Eye e ações de fase posterior. Custos e potências não especificados são reutilizados de handlers DSP.

### Repertório e recursos de chefes por aparição

O controlador resolve habilidades da aparição separadamente das habilidades copiadas durante o combate. Matador, Dante, Raidou e Bishamonten usam a lista da aparição e conservam o ataque básico como reserva. O nível usado para montar a ficha de um chefe não libera ações de outras aparições. A ficha de compêndio de Dante continua com os mesmos desbloqueios e Bullet Time reutiliza a animação de Twosome Time.

HP e SP documentados para uma aparição ou fase agora são também os máximos temporários em combate. Cura, dano proporcional e custo percentual consultam esses máximos. Os perfis temporários não são serializados.

Chefes com perfil documentado podem escolher suporte mesmo quando o serviço os cria com a tática automática de ataque. A IA prioriza Red Capote quando Matador está sem seu bônus pessoal e tem SP para o usar. White, Red e Black Rider tentam invocar os respectivos auxiliares quando estão sem acompanhantes na abertura. As invocações obedecem ao limite de instâncias e entram no Time B sem propriedade do jogador. A rotina de chefes temporários as inclui no encerramento e as exclui do save e do checkpoint.

Nos Riders, Soul Divide reduz HP corrente pela metade e pode aplicar Mute. Eternal Rest exige Sleep. Pestilence aplica dano Almighty e derrota o alvo se ele já estiver envenenado. God's Bow usa a afinidade de Luz. O controlador aceita os nomes `light` e `expel` para consultar as imunidades do catálogo no mesmo fluxo. Os efeitos novos valem para as aparições de chefe.

As Moirae usam a ficha do encontro em grupo quando Clotho, Lachesis e Atropos estão juntas, inclusive na primeira visita a esse encontro do DSP. A IA dá mais peso à cura de Clotho e ao suporte de Lachesis. Atropos utiliza os ataques documentados dos quatro elementos. O perfil individual mantém a lista específica quando acionado em um encontro separado.

Os arcanjos aplicam as fichas de aparição do guia e o controlador usa as afinidades tabuladas dos chefes mapeados. Provoke nas aparições de Dante e Raidou restaura 30 SP, limitado ao máximo, e aplica as mudanças de defesa e ataque.

Bael's Bane pode marcar Demi-Fiend temporariamente com a forma de mosca. Ela expira após duas ações do alvo e fica separada de outros estados de combate. O catálogo mantém a forma auxiliar inelegível como combatente. A etapa visual continua reservada à Fase J.

No encontro com Kagutsuchi, o ciclo local vai de New a Full e de volta a New. O DSP avança um passo ao concluir o lado do jogador e dois passos com Phase Shift, que custa 20 SP e um turno comum. A IA dá mais peso a Vast Light e Infinite Light em Full. O avanço por rodada e os pesos são adaptações do DSP à ausência de exploração.

Nas três batalhas com dois corpos, a transição de HP substitui as ações exclusivas da primeira fase pelas da segunda. Os ataques comuns às duas tabelas permanecem disponíveis. Ações tradicionais compartilhadas usam os parâmetros DSP da ficha do chefe ou de uma ficha do catálogo com a mesma habilidade. As ações especiais de Aciel, Daisoujou, Samael e Albion têm handlers específicos de redução de HP, drenagem, estados ou restauração dos Zoas.

### Grupo inicial

Uma campanha nova começa com Demi-Fiend e Pixie vivos. Pixie é associada ao Time A e ambos entram no checkpoint inicial, de modo que a morte do protagonista restaure a dupla salva. A concessão usa a ficha, nível, skills e regras normais de Pixie; não concede XP ou níveis artificiais. Uma chave persistida impede concessão repetida, e saves que já passaram do primeiro marco não ganham Pixie retroativamente. Isso é uma escolha de onboarding do DSP para o crossover, não uma regra atribuída ao Nocturne.

### Eligor e Replicate

O perfil de mini-chefe de Eligor usa 700 HP/200 MP e o kit da ficha Fallen Eligor. Gathering tenta convocar Dis, Yaka e Incubus como reforços inimigos, parando quando o limite de quatro membros da equipe é atingido. Rampage usa dano físico de área, potência 1 e de um a três hits com precisão-base 75; esses parâmetros são DSP, pois a referência só fornece o nome. Ongyo-Ki usa Replicate para criar duas cópias temporárias de 1 HP. Cópias são alvos comuns, não agem, não rendem XP e desaparecem ao encerrar a luta.

O mini-chefe Nekomata usa 160 HP/72 MP, drena Force e é fraco a Elec. Sua aparição usa Marin Karin e Feral Claw (a fonte da aparição chama a segunda habilidade de Claw; o detalhe e animação DSP reutilizam Feral Claw). Flauros Hallel e Ose Hallel têm repertórios de chefe explicitamente limitados às listas ENC, separados dos perfis gerais.

O bestiary avisa que o autor não confirmou o kit do mini-chefe Incubus/Koppa. Nesse encontro, o DSP reusa as habilidades das fichas comuns como adaptação própria e não declara equivalência com Nocturne. Os guias locais de Ahriman documentam dois corpos, recursos e ações, mas não uma restrição específica de comandos para o jogador; o DSP não cria uma regra desse tipo.

### Fase L — níveis de chefe e validação da rota

- **Evidência documental:** `BOSS_PROGRESSION.md` separa 60 entradas runtime, espécies/grupos/variantes, região de campanha e referências nominais consultadas. A fonte solo é um desafio Hard deliberadamente sem aliados em batalha; seus níveis não se transferem automaticamente para a formação DSP.
- **Forneus:** guia solo relata chegar ao nível 9 antes de sair do Hospital, não declara esse como nível de vitória. BEST marca nível de chefe `?`; ENC espécie Forneus Lv20 é um dado de espécie, não nível do boss ou do jogador. O DSP testa uma hipótese de preparação 5–9 com aliados legitimamente disponíveis; não exige Focus.
- **Outros marcos encontrados:** nível 20 é uma meta razoável para o trecho do Amala Network/Spectre e permite Counter no desafio; Matador não recebe um nível numérico de jogador no seu trecho, que recomenda Counter/Focus. O trio Moirae está descrito como “at least Level 45” por causa das skills de anulação. Lv127 pertence ao plano de skills para Masakado no contexto Kagutsuchi/Lucifer, não é requisito de Kagutsuchi.
- **Fato do código, correção em andamento:** gate de chefe passou a depender de ordem/streak, não de unlock de skill. `bossEncounterLevel` não eleva o valor pelo maior skill unlock. O fallback de level de catálogo ainda é proxy DSP quando BEST/ENC deixam `Level: ?`; não é rotulado como level original. Isso não configura gate mínimo de aparição.

### Fase L — progressão exclusiva do jogador e checkpoints (implementação em validação)

- Só instâncias `playerOwned` recebem XP, `levelsGained`, level-ups e notificações de skill. O único caminho de produção de XP é `TeamBattleController::finishBattle`; o caminho de reserva Watchful já requer `playerOwned`. `Service::startBattle` marca Time B como não-owned e desloca instâncias owned para Time A.
- Instâncias comuns começam de `DemonSpecies::stats` carregado do JSON. O level interno de boss agora usa `bossEncounterLevel`, que retorna exatamente o level da definição; não há escalonamento por nível do Demi-Fiend, streak, unlock de skill ou derrotas. `bossAppearanceVitals` aplica só HP/SP fixos e perfis de aparição; transições de fase também mudam somente os vitals previstos. Skills de aparição não mudam nível/atributos permanentes.
- Checkpoint versão 2 contém roster player-owned ativo (inclusive mortos), roster exorcizado separado, equipe atribuída, vitórias/desbloqueios, ledger comum, streaks, sightings, stage, concessão da Pixie e efeitos pendentes de itens associados a instâncias salvas. Skills disponíveis são derivadas do nível salvo; o motor não guarda pontos de atributo nem slots de skills equipadas separados. O DSP não tem inventário geral persistente: pickups têm efeito imediato/pendente e são consumidos.
- Restore exige version 2, campos obrigatórios tipados (incluindo stage), linhas com IDs únicos, espécies existentes, `playerOwned=true`, campos permanentes/XP válidos e equipes atribuídas às instâncias do snapshot. Snapshot incompleto, mapa de equipe inválido ou item pendente inválido é recusado antes de substituir o elenco. Formato desconhecido nunca é aceito como v2.
- `Service::save()` escreve preferências atuais e projeta todo estado da campanha do snapshot, não do estado corrente; fechamento/autosave não grava progresso de sessão. `captureCampaignCheckpoint()` usa `QSaveFile` por meio de `ConfigurationManager::save` somente na criação inicial e em marcos de chefe que avançam stage (Forneus, Matador, Thor, Mizuchi, Sakahagi, Surt, Mada). Vitória comum, unlock, level-up, summon, exorcise, revive e derrotas não avançam o snapshot. O CLI `config set` bloqueia também `assignedTeams`, `campaignStage`, `commonEnemyUnlocks` e as flags da campanha, para não fabricar dados que um futuro marco salvaria.
- Derrota do Demi-Fiend restaura as cópias JSON do checkpoint (rollback de roster, progresso e ledger). Um aliado exorcizado é mantido em `exorcisedPlayerInstances` na sessão; invocá-lo reutiliza identidade/progressão. Um monstro não owned nunca entra no snapshot. Uma espécie desbloqueada depois do checkpoint fica bloqueada após rollback e sua instância desaparece; ao desbloqueá-la novamente, uma nova invocação vem do JSON.
- Save legado sem a versão 2 não é interpretado como snapshot válido. Antes de iniciar estado inicial novo, o `config.json` antigo é copiado byte a byte como `config.json.pre-checkpoint-v2-<UTC>.bak`; display, áudio e atalhos permanecem na configuração carregada. Campos de campanha antigos, equipes atribuídas e itens pendentes são limpos. Se backup falhar, startup aborta sem editar o arquivo. A campanha começa com as definições JSON de Demi-Fiend nível 1/30 HP/12 SP e Pixie aliada.
- Evidência observada até agora: build Linux completo passou; `core`, `campaign-starter-headless` e `campaign-checkpoint-recovery` passaram. A suíte integral e as três campanhas contínuas ainda não foram executadas após essa mudança. Windows não testado.
- **Jogador automático:** o harness tenta respeitar ownership, limite de 3 aliados, desbloqueios, skills de nível atual, afinidades, cura, revive e dispels. O primeiro diagnóstico encontrou 10 tentativas sem vitória de campanha contra Forneus (as batalhas terminaram Time A win com Demi-Fiend KO, que exige rollback); foi acrescentada prioridade maior de cura ao protagonista. Essa mudança ainda requer reprodução. Limite diagnóstico segue 100 batalhas comuns/10 tentativas de chefe por trecho.
- **XP de diagnóstico:** reportar recompensa produzida pelo policy de produção, e zerar o contador diagnóstico após rollback real do checkpoint; isso separa XP obtida da XP ainda persistente. Não é dado de referência do Nocturne.
