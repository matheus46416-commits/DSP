# Plano de testes por fase

## Regras
Toda regra aleatória deve aceitar RNG controlável ou seed reproduzível. Testar limites, inválidos e interações. Não enfraquecer expectativas para obter aprovação; mudança deliberada de regra exige atualizar justificativa e teste. Testes do usuário registram comando, plataforma, configuração, quantidade e falhas. A apresentação visual não substitui validação da regra.

| Fase | Testes a criar/estender | Critério |
|---|---|---|
| F0 baseline | CTest completo e repetição direcionada de falhas | saída e ambiente registrados; nada declarado sem log |
| F1 dados/schema | catálogo/roster; invalid minLevel, base stat, affinity, unlock, effect, target, baseAccuracy e custo; XP/save legado; aparições | concluída: schema estrutural e domínios observados cobertos; sem alegar que limites DSP são fórmulas originais |
| F2 fluxo | start/turn/target/end/cancel/report, múltiplos efeitos adiados e RNG controlado; integração desktop para relatório | concluída: invariantes reproduzíveis no core e relatório/timeout/clique verificados no desktop |
| F3 XP | limiar -1/igual, XP negativa, multi-level/cap, round-trip parcial/derrotado/legado, unlock de skill, recompensa normal e chefe X5, diferença Demi-Fiend/enemy, reserva fora da luta | validada: todos os casos direcionados e CTest integral Linux 65/65; balance de campanha permanece na F14 |
| F4 cálculos | políticas puras para dano, cura, HP cost, hit/evasion/crit, variance, hit count; alvos/controller; integração Focus/Pierce; invalid/extremos e composição | concluída após CTest integral Linux; counter explicitamente unsupported no catálogo não recebe regra inventada; reabrir se for suportado |
| F5 afinidades | tabela affinity damage/resolução, barrier/ward/Pierce, físico/híbrido, Null/Drain/Repel, multi-target e estados de ícones Press Turn | concluída após validação integral Linux; F6 em andamento |
| F6 statuses/buffs | max/min stage, stack, duração, limpa, imunidade, morte/troca e itens | helper e policy testados; poison 1 turno integrado; build completo; CTest integral 66/66; roster 266/266 |
| F7 skill catalog | campos e efeitos, unlock, custo, target e rota de animação | concluída: alvo de contrato e regressões de catálogo/rotas/efeitos; CTest integral 67/67, roster 266/266 |
| F8 elenco/aparições | validador de todos os JSON; aliados vs inimigos/chefes | policy Thor/Dante cobre quatro valores HP/MP por ordinal, fallback preserva catálogo; novo teste cobre ordinal 0/1, inválido e fallback. Linux: build completo passou, CTest 68/68 (2.412,65 s), roster 266/266 (1.758,20 s), zero skip/omissão |
| F9 crossover | invariantes JSON e amostras por franquia; combate misto e saves | `nocturne-crossover-contract` percorre os 69 sem `nocturneSource`, valida contrato comum, luta Mario/Steve vs Pixie/Imp, ação física e save. Build completo; CTest integral 69/69, 2.499,71 s, roster 266/266 em 1.825,82 s. Uma falha visual transitória passou isolada e nas duas integrais seguintes |
| F10 encounters | banda Demi-Fiend, fallback esparso, nível coletivo, quantidade por fase, capacity, RNG seeded/distribuição; integração com sequências e bloqueio de boss | policy pura coberta; 120.000 rolls seed fixada, 4 bins com tolerância absoluta 700 (0,58% de N; >7 desvios-padrão esperado), e cenários boss existentes passam; campanha permanece para F14 |
| F11 compendium/save | elenco inicial só Demi-Fiend, level-44 bloqueado, protagonista Time A, Time B inválido, derrota/empate do protagonista, rollback persistido ao último chefe, revive de aliados/migração | novo `battle-campaign-protagonist` direcionado passou 1/1; suíte integral com a correção pendente |
| F12 IA comum | helper ponderado com RNG fixo; integração de recursos/tática/alvos, condições e fallback DSP; NON original sem tabelas | concluída como aproximação DSP; build passou; CTest integral 72/72, 0 falhas/skips/omissões, 2.413,65 s; roster 266/266 em 1.708,20 s; filtro ausente |
| F13 chefe IA | fallback comum para Baal Avatar/Ahriman/Noah/Kagutsuchi: ação desbloqueada, recurso, alvo; aberturas/fases/AISCR não disponíveis | `nocturne-boss-ai-fallback` passou direcionado 1/1; não cobre sequências AISCR especiais que não foram fornecidas |
| F14 balance | 32 duelos espelhados com iniciativa alternada; 8 microcampanhas × 4 encontros; ações, HP/MP e término | 16/16 vitórias no duel sample; 8/8 microcampanhas completas; 32/32 encounters; limites de escopo documentados |
| F15 aceitação | Linux integral e roster completo; Windows e manual quando disponível | Linux 74/74 e roster 266/266; Windows nativo bloqueado (sem toolchain) e manual pendente |

## Ambiente atual
- Há display X11 disponível (`DISPLAY=:0.0`) e os testes desktop rodam; GTK emite avisos de temas, sem impedir a execução.
- Windows nativo não testado: ambiente Linux sem `x86_64-w64-mingw32-g++`/toolchain Windows. `wine` está presente, mas não conta como validação nativa.

## Execução desta sessão (2026-12-21)
- `cmake --build build-linux -j2`: passou; compilou e vinculou os alvos afetados.
- `ctest --test-dir build-linux --output-on-failure -R '^(core|animation-sampling|interactions|progression|rule-migration|critical-interactions|simulation-policies|stability-stress|asset-integrity|external-rules|character-definitions|arena-catalog|sprite-actions|move-timing|catalog-audit|nocturne-roster|nocturne-visual-assets|benchmark-report|native-vision-detector-self-test|shared-desktop-hit-testing|shared-desktop-frame-coherence|shared-desktop-facing|carry-attachment-regression|item-catalog-and-pickup|attack-effects|status-vfx|nocturne-routes|encounter-vfx)$`: 28/28 passaram (46,51 s).
- Depois de acrescentar rejeição de `skillDetails.effect` sem handler: build passou e `ctest --test-dir build-linux --output-on-failure -R '^(character-definitions|catalog-audit|nocturne-roster|progression|core)$'` passou 5/5 (37,48 s).
- Depois da integração de amostragem ponderada na IA DSP, `ctest --test-dir build-linux --output-on-failure -R '^(core|animation-sampling|interactions|progression|rule-migration|critical-interactions|simulation-policies|stability-stress|asset-integrity|external-rules|character-definitions|arena-catalog|sprite-actions|move-timing|catalog-audit|nocturne-roster|nocturne-visual-assets|benchmark-report|native-vision-detector-self-test|shared-desktop-hit-testing|shared-desktop-frame-coherence|shared-desktop-facing|carry-attachment-regression|item-catalog-and-pickup|attack-effects|status-vfx|nocturne-routes|encounter-vfx)$'`: 28/28 passaram (46,36 s). O teste core cobre pesos relativos, pesos zero/negativos e desempate reprodutível; o teste de revive usa ação manual controlada para não depender da política aleatória.
- Resultado enviado pelo usuário: `ctest --test-dir build-linux -L 'presentation|vision' --output-on-failure`, 5/20 passaram e 15 falharam rápido. A causa reproduzida foi fixture moderno sintético sem `affinities`; após completar o fixture, o mesmo comando passou 20/20 em 406,14 s (GTK emitiu avisos de temas, mas todos passaram). O teste isolado level-center passou em 8,29 s.
- Execução anterior de `cmake --build build-linux -j8 && ctest --test-dir build-linux --output-on-failure` ficou em `roster-rendering` após testes 1–19. Esse resultado histórico foi supersedido pela validação integral posterior, que concluiu o roster e passou 65/65.
- Diagnóstico controlado do roster: `env DSP_ROSTER_FILTER=Steve timeout 120s build-linux/dsp-rendering-smoke-tests --all-characters` passou 1/1; `env DSP_ROSTER_FILTER=DemiFiend,JackFrost,Thor,Herobrine timeout 180s build-linux/dsp-rendering-smoke-tests --all-characters` passou 4/4. O teste abre um renderer por ficha, captura repetidamente frames no summon, testa contato de colisão em duas direções e cada animação em três tempos; isso dá custo alto por personagem. Filtros servem para localizar regressões, não substituem a verificação integral.
- Depois de adicionar contratos `target` e campos numéricos ao schema: build Linux passou e `ctest --test-dir build-linux --output-on-failure -R '^(character-definitions|catalog-audit|nocturne-roster|progression|core)$'` passou 5/5 (37,62 s).
- `cmake --build build-linux --target dsp-desktop-tests -j8 && ctest --test-dir build-linux --output-on-failure -R '^battle-boss-progression$'`: build passou; teste passou 1/1 em 17,81 s. Confirma 72 entradas de aparição, 68 espécies com definição individual, e a repetição de Thor, Dante, RaidouKuzunohaXIV e Bishamonten. A verificação usa `catalog/characters/*.json`, pois aparições de chefes não precisam estar no elenco invocável `catalog/demons.json`.
- `cmake --build build-linux --target dsp-core-tests -j8 && ctest --test-dir build-linux --output-on-failure -R '^core$'`: build passou; `core` passou 1/1 em 0,28 s após acrescentar a asserção de cancelamento. O compilador emitiu avisos `nodiscard` em três chamadas `QFile::open` preexistentes nas linhas 235, 252 e 261; não são falhas deste teste.
- `ctest --test-dir build-linux --output-on-failure -R '^(core|progression|character-definitions|catalog-audit|nocturne-roster|battle-boss-progression)$'`: 6/6 passaram em 55,36 s após o conjunto de alterações documentais e as duas regressões novas/ajustadas.
- `cmake --build build-linux -j8`: passou; Ninja reportou `no work to do` após o rebuild do core.
- `ctest --test-dir build-linux --output-on-failure -R '^(core|simulation-coordination|simulation-policies|battle-presentation-level-center|battle-presentation-facing|battle-presentation-unlock-visible|battle-presentation-unlock-layout|battle-presentation-unlock-skip|battle-report-timeout-sync|battle-report-click-sync|battle-boss-progression)$'`: 11/11 passaram em 95,13 s.
- Após acrescentar o harness de efeitos em área (targets manuais, ambos os VFX, barreira conjunta a impactos e cancelamento com dano resolvido), `cmake --build build-linux --target dsp-core-tests -j8 && ctest --test-dir build-linux --output-on-failure -R '^core$'` passou; core 1/1 em 0,28 s. Um primeiro build detectou colisão de nome local (`caster`); o identificador do fixture foi renomeado e o build/teste então passou. Os três avisos `nodiscard` em QFile permanecem preexistentes.
- F3: `cmake --build build-linux --target dsp-core-tests dsp-simulation-policy-tests dsp-progression-tests -j8` passou; `ctest --test-dir build-linux --output-on-failure -R '^(core|progression|simulation-policies)$'` passou 3/3 em 18,65 s para limites/fallback da fórmula. A integração de Demi-Fiend exigiu repetir o build/teste core após usar catálogo completo e snapshot pré-batalha, em vez de alterar estatísticas derivadas diretamente; `core` então passou 1/1 em 17,77 s. Três avisos `nodiscard` QFile antigos continuam.
- Validação final da Fase 3 sem filtros: `cmake --build build-linux -j"$(nproc)" && ctest --test-dir build-linux --output-on-failure`; build passou sem trabalho pendente e CTest passou **65/65**, 0 falhas, 2.397,04 s. O teste `roster-rendering` passou em 1.747,70 s; nenhum teste foi omitido.
- F4 após a suíte final da F3: `cmake --build build-linux -j"$(nproc)"` passou (33 passos); `ctest --test-dir build-linux --output-on-failure -R '^(core|simulation-policies|attack-effects|battle-presentation-level-center)$'` passou 4/4 em 32,13 s. Cobriu hit chance pura, core, ataques e integração desktop. A suíte integral de 65 testes foi executada antes dessa alteração pequena da F4.
- `ctest --test-dir build-linux --output-on-failure -R '^(summon-black-fade|simulation-coordination|alpha-mask|shared-desktop-drag-stability)$'`: passou 4/4 em 10,96 s.
- O resumo histórico 64/65 referia-se a execuções separadas com roster pendente; foi supersedido pelo resultado final integral 65/65 abaixo.
- Inclui XP comum/boss x5, persistência XP parcial/legada/derrotado, multi-level/cap, schema inválido, Pierce e políticas de encontro level-band/fallback.
- A suíte CTest integral Linux passou 65/65. Os 20 testes `presentation|vision` também passaram após corrigir o fixture. Nenhuma expectativa de produção foi relaxada. Windows permanece não testado.
- `git diff --check -- . ':(exclude)catalog/characters/DemiFiend.json'`: passou. DemiFiend não foi normalizado por carregar conteúdo local preexistente e CRLF.

## Baseline
Os comandos executados no checkout foram:
```sh
cmake --build build-linux -j"$(nproc)"
ctest --test-dir build-linux --output-on-failure
```
Em Windows, usar o preset/comando existente no repositório e registrar a saída. Não inferir compatibilidade Windows de um teste Linux.

## Validação F4/F5 (2026-12-22)
- `cmake --build build-linux -j"$(nproc)"`: passou após extrair policies e adicionar afinidade F5 (42 passos). Três avisos `nodiscard` em QFile dentro de `tests/core_tests.cpp` continuam preexistentes.
- `ctest --test-dir build-linux --output-on-failure -R '^(simulation-policies|core|attack-effects)$'`: 3/3 passaram em 23,55 s após as policies e teste de tabela affinity.
- `ctest --test-dir build-linux --output-on-failure` foi executado sem filtros após build: **65/65 passaram**, 0 falhas, total 2.434,68 s; `roster-rendering` passou em 1.786,53 s e `native-item-vision` em 106,27 s.
- Windows não foi testado.

- Resultado integral após F4/F5 (Linux): build completo `cmake --build build-linux -j"$(nproc)"` passou; `ctest --test-dir build-linux --output-on-failure` passou **65/65**, 0 falhas, 2.434,68 s, sem filtros. `roster-rendering`: 1/1 em 1.786,53 s; `native-item-vision`: 1/1 em 106,27 s. Windows não testado.

- Repetição final integral após correção de critical base: build completo passou; CTest sem filtros **65/65**, 0 falhas, 2.443,01 s; `roster-rendering` 1.797,40 s e `native-item-vision` 105,92 s.

## F5/F6 após a extração de afinidades (Linux)
- `cmake --build build-linux --target dsp-core-tests dsp-simulation-policy-tests -j"$(nproc)"`: passou.
- `ctest --test-dir build-linux --output-on-failure -R '^(core|simulation-policies)$'`: passou 2/2 em 17,75 s, incluindo tabelas de resolução, combinações de outcomes, cenários físicos Null/Drain sem Pierce e transições de ícones.
- Atualização de stage F6: os mesmos alvos foram recompilados; o recorte 2/2 passou em 17,75 s.
- A validação integral de 65 testes ainda deve ser repetida depois de todas as alterações F5/F6 desta retomada; não inferir sucesso a partir dos recortes.

## Aceitação integral final F5/F6 (Linux)
- Build completo `cmake --build build-linux -j"$(nproc)"`: passou (33 passos).
- Contagem `ctest --test-dir build-linux -N`: 65 testes registrados.
- Suíte sem filtros `env -u DSP_ROSTER_FILTER ctest --test-dir build-linux --output-on-failure`: **65/65 Passed**, 0 Failed, 0 Skipped/Not Run, 2.404,16 s.
- `build-linux/Testing/Temporary/LastTest.log`: `Roster rendering: 266/266 passed; failed:`. Total de arquivos JSON ativos em `catalog/characters/`: 266; nenhum filtro de roster aplicado.
- `native-herobrine-vision` passou 13 screenshots em 36,78 s; `native-item-vision` passou 29 itens/329 amostras, 0 falhas, em 106,22 s.
- Uma execução integral anterior falhou uma vez no cleanup de temp do native Herobrine vision; a repetição isolada passou, e a suíte integral final também. Teste não foi alterado.

## Aceitação F6 / início F7 (Linux, 2026-12-22)
- `cmake --build build-linux -j"$(nproc)"`: passou, 111 passos.
- `ctest --test-dir build-linux -N`: 66 testes registrados após adicionar `nocturne-phase6-policies`; `DSP_ROSTER_FILTER` estava ausente.
- Primeira suíte completa `env -u DSP_ROSTER_FILTER ctest --test-dir build-linux --output-on-failure`: 65/66; `roster-rendering` falhou só em Blob (265/266), 2.331,14 s. A execução dirigida diagnóstica de Blob e Blaze+Blob passou; nenhum teste foi modificado.
- Repetição integral do mesmo comando: 66/66 passou, zero omitidos/skips, 2.464,78 s. `LastTest.log` confirma `Roster rendering: 266/266 passed; failed:` e o catálogo ativo tem 266 JSON.
- F7: alvo novo `nocturne-skill-contract` adicionado após o snapshot integral. Rodar build/teste direcionado após validar a mudança; a próxima suite completa deverá incluir 67 testes.
- Validação inicial F7: build do alvo `dsp-nocturne-skill-contract-tests` passou; CTest dirigido `nocturne-skill-contract` passou 1/1 em 0,04 s. Esse incremento de loader/teste não está coberto pelo resultado integral de 66 testes; suíte integral seguinte deverá listar/executar 67.
- Validação final F7 (Linux): build completo `cmake --build build-linux -j"$(nproc)"` passou; os direcionados `character-definitions`, `catalog-audit`, `nocturne-roster`, `nocturne-routes`, `attack-effects` passaram 5/5 em 26,79 s. Integral `env -u DSP_ROSTER_FILTER ctest --test-dir build-linux --output-on-failure` passou 67/67, 0 falhas, 2.482,63 s. `LastTest.log` confirmou 266/266 personagens; zero filtros/omissões/skips.
- Uma execução integral intermediária de F7 reportou 66/67 por obstrução momentânea de HUD pelo dock em `native-herobrine-vision`; artefato visual guardado no build, execução isolada passou 1/1 e a repetição integral seguinte passou 67/67, 2.482,63 s. O roster dessa execução passou 266/266 em 1.830,66 s.


## Início F10 (Linux)
- `cmake --build build-linux -j"$(nproc)"`: passou após extrair a policy de tamanho de grupo; avisos `nodiscard` preexistentes em `tests/core_tests.cpp`.
- `ctest --test-dir build-linux --output-on-failure -R '^nocturne-encounter-group-policy$'`: passou 1/1 em 0,01 s. Esta é validação direcionada da mudança F10, não suíte integral após a alteração.


## Fase 11 — novos contratos de revive
- `nocturne-compendium-revival-contract`: species dead-only bloqueada, boss lock, espécie duplicada viva disponível, ausência de pool invocável, derrota→JSON→restore→revive, ID/level/XP/MP preservados, taxa/ID inválidos e segunda tentativa em unidade viva.
- Regressões direcionadas executadas: `core`, `progression`, `simulation-coordination`, `nocturne-compendium-revival-contract`, `nocturne-crossover-contract`. Um primeiro core falhou com integração que pressupunha unidade no manager depois da remoção visual; o código foi corrigido e o core + teste novo passaram 2/2.
- Critério de aceitação ainda exige build completo e CTest integral atualizado, sem skips e com roster 266/266.


## Aceitação F11 / início F12 (Linux, 2026-12-22)
- F11: `cmake --build build-linux -j"$(nproc)"` passou sem trabalho pendente; `ctest --test-dir build-linux -N` listou 71; `env -u DSP_ROSTER_FILTER ctest --test-dir build-linux --output-on-failure` passou 71/71 em 2.460,34 s, 0 skips/omissões. Log: `Roster rendering: 266/266 passed; failed:`; 266 JSON ativos; filtro ausente.
- F12: `nocturne-non-weight-policy` usa seed `0xA17`, 120.000 amostras, pesos 1:3:0, tolerância 700 (cerca de 4,7σ em cada proporção marginal), boundaries, pesos inválidos e posições duplicadas. Build e teste isolado passaram.


## Fase 12 — IA comum (alvo independente adicionado)
- `nocturne-non-weight-policy`: pesos vazios/zero/negativos, boundaries, duplicate positions; 120.000 amostras QRandomGenerator seed `0xA17`, pesos `1:3:0`, tolerância absoluta 700 para cada frequência positiva (~4,7σ marginal); integração real do CombatAI com RNG fixo, Bufu/Mabufu proibidos com 0 MP e tactic attack rejeitando Dia. Alvo compilado e passou isolado 1/1 em 17,59 s.
- Suíte integral após a adição F12 passou 72/72 em 2.413,65 s (resultado registrado nesta seção). O seletor NON original não está disponível para testar; essa lacuna deve continuar explícita.


## Aceitação F12 / início F13 (Linux, 2026-12-22)
- Build: `cmake --build build-linux -j"$(nproc)"` — passou (`ninja: no work to do`). Enumeração: `ctest --test-dir build-linux -N` — 72 testes.
- Integral sem filtro: `env -u DSP_ROSTER_FILTER ctest --test-dir build-linux --output-on-failure` — **72/72 Passed**, 0 Failed, 0 Skipped/Not Run, **2.413,65 s**.
- Roster: saída do processo integral informa `roster-rendering` Passed 1/1 em 1.708,20 s; `LastTest.log` é atualizado por chamadas CTest concorrentes em outro processo e não reteve o stdout desta execução. O CTest stdout integral confirma aprovação; catálogo ativo tem 266 JSON, e o filtro foi unset explicitamente. A linha de progresso do alvo no stdout foi `20/72 ... Passed 1708.20 sec`.
- Teste novo F12 `nocturne-non-weight-policy` passou dentro da suíte (27/72, 17,28 s); nenhum teste existente foi editado. Windows não testado.
- F13: testes de sequência, limiar e alvo por chefe só serão acrescentados se a fonte existente fornecer condições/ações concretas; os artefatos citados no relatório não estão disponíveis no checkout.

- Início F14: identificar harness de simulação existente e definir medições seedáveis de progresso, duração, XP, HP/MP e softlocks sem alterar testes preexistentes. A suíte integral atualizada deve executar 73 testes após o novo contrato F13.

- Revalidação integral Linux após adicionar contratos F13/F14: `cmake --build build-linux -j"$(nproc)"` passou (111 passos); `ctest --test-dir build-linux -N` = 74; `env -u DSP_ROSTER_FILTER ctest --test-dir build-linux --output-on-failure` = **74/74 Passed**, 0 Failed, 0 Skipped/Not Run, **2.482,64 s**. `LastTest.log`: `Roster rendering: 266/266 passed; failed:`; catálogo ativo contém 266 JSON.
- Uma execução integral precedente de 73 testes falhou apenas `herobrine-visibility-recovery` no posicionamento final do item; a execução isolada subsequente passou (1/1, 34,35 s), e a integral final passou (74/74, teste 61/74 em 34,02 s). Sem alteração de teste.


## Aceitação F14/F15 (Linux, 2026-12-22)
- F14 direcionado: `ctest --test-dir build-linux --output-on-failure -R '^nocturne-campaign-balance$'` passou 1/1 em 17,72 s; execução direta registrou 32 duelos, 16/16 vitórias, média 25 ações, 8/8 microcampanhas de quatro encontros e média 3 ações/encontro.
- Final Linux: build completo passou (111 passos); enumeração CTest=74; integral sem filtro `DSP_ROSTER_FILTER`= **74/74**, 0 Failed/Skipped/Not Run, **2.482,64 s**. `LastTest.log`: `Roster rendering: 266/266 passed; failed:`; 266 fichas JSON ativas.
- Sem alteração de teste existente. Falha transitória anterior `herobrine-visibility-recovery` passou isolada e na integral final. Windows e inspeção manual não foram executados.


## Correção de protagonista/checkpoint (2026-12-23)
- `cmake --build build-linux --target dsp-desktop-tests -j"$(nproc)"`: passou.
- `ctest --test-dir build-linux --output-on-failure -R '^(battle-campaign-protagonist|battle-boss-progression)$'`: passou 2/2 em 38,23 s após corrigir o programa e o fixture de nível do teste autorizado.
- O novo cenário verifica campanha nova apenas com Demi-Fiend, summon de Dionysus nível 44 bloqueado, duplicata/exorcismo manual negados, Team 2 negado, protagonista movido para Time A quando listado no pedido do adversário, e derrota restaurando XP/roster/bossWins ao checkpoint Thor.
- A pendência histórica de integral foi resolvida na validação final abaixo.
- Validação final após correções dos fixtures: `cmake --build build-linux -j"$(nproc)"` passou; `ctest --test-dir build-linux -N` listou 75; `env -u DSP_ROSTER_FILTER ctest --test-dir build-linux --output-on-failure` passou 75/75 (0 falhas, skips, Not Run ou omissões), total 2.571,97 s. `LastTest.log` registra `Roster rendering: 266/266 passed; failed:`; existem 266 fichas JSON ativas. O recorte autorizado dos alvos conflitantes passou 9/9.
- Os testes existentes ajustados sob autorização foram apenas os fixtures necessários: definição visual de Michael agora declara nível 90 e checkpoint sintético explícito; cenários Herobrine declaram bypass de summon apenas para o harness; arena fade usa `DSP_BENCHMARK_CONTROLLED` por testar party sintética. As verificações de produção permaneceram intactas; o novo `battle-campaign-protagonist` é aditivo.
- Windows nativo e inspeção manual continuam pendentes.
- Regressão de posição pós-derrota: `battle-campaign-protagonist` agora força cache nativo obsoleto no canto, restaura o checkpoint, compara posição do modelo/janela, executa callback de arrasto e confirma que a posição arrastada persiste. O teste passou isolado 1/1 em 19,17 s e na integral final.
- Validação integral após o ajuste visual: build completo `cmake --build build-linux -j"$(nproc)"` passou; `ctest --test-dir build-linux -N` listou 75; `env -u DSP_ROSTER_FILTER ctest --test-dir build-linux --output-on-failure` passou **75/75**, 0 falhas/skips/Not Run, em **2.599,51 s**. `LastTest.log`: `Roster rendering: 266/266 passed; failed:` (1.791,57 s). Windows nativo não testado.
## Portão de auditoria corretiva

- Matriz de aceitação: `docs/nocturne/CORRECTIVE_TRACEABILITY.md`.
- Auditoria de fontes não altera os testes existentes. Para a remoção dos 15 IDs, o usuário autorizou apenas os testes diretamente dependentes, preservando a função de regressão; não estender essa autorização a fixtures sem dependência.
- Evidências confirmadas: 266 JSON válidos/266 IDs distintos; 15/15 IDs selecionados aparecem no catálogo ativo; `ProtagonistMosca` existe como ficha JSON. O número deve ser recontado depois das mudanças, nunca hardcoded.
- Resultado Linux de 75/75 e roster 266/266 em 2.599,51 s pertence ao HEAD anterior `f48714b` e antecede a trilha corretiva. Não valida alterações futuras nem os critérios recém-adicionados.
- Fase A deverá rodar build, enumeração e CTest integral com roster sem filtro; `LastTest.log` deverá mostrar X/Y e Y corresponder ao total pós-alteração. Fases com VFX exigem capturas multi-frame e inspeção real.
- Fase B deverá cobrir catálogo, invocação, CLI, encontros, campanhas, assets, save/checkpoint legado e whitelist de preservação (Master Hand, Mario convencional, Sonic, elenco Brawl e demais explicitamente não removidos). Alterações de testes limitam-se a dependências autorizadas.
- Fases A/B (2026-12-23): build Linux integral passou; `ctest -N` = 76; recorte direcionado = 12/12; roster isolado = 250/250; CTest integral sem filtro = 76/76 em 2.310,84 s, zero falhas/skips/Not Run. Log final: `Roster rendering: 250/250 passed`, 1.497,68 s. `DSP_ROSTER_FILTER` foi removido do ambiente.
- Casos existentes alterados sob autorização e somente por dependência direta: remover expectativas/fixtures de Sandbag/Mewtwo; recomputar o total de aparições de chefe (71 entradas/67 espécies); o teste de empate usa fixture inerte que mantém a asserção de draw; o teste de definição compara IDs de combate e exclui explicitamente a ficha auxiliar Mosca.
- Validação integral inicial (76 testes) teve falhas em `summon-anatomy-regression` e `battle-boss-progression`. O primeiro passou isolado e na repetição final; o segundo passou após atualizar apenas as contagens diretamente afetadas pela remoção de Mewtwo. A repetição integral final passou 76/76.
- Windows nativo não validado. Manter a validação de catálogo/inventário sem contar `ProtagonistMosca` como personagem independente.
- Fases C–L adicionam progressão de campanha completa; o antigo teste de 8×4 encontros é microcampanha e não é aceitação de campanha integral.

## Fase C corretiva — etapas de campanha
- Novo alvo `nocturne-campaign-stages`: catálogo de produção, pool Hospital, separação por etapa, nível alto sem vazamento, espécie de crossover/Mosca fora do pool, seleção seedada, transições de chefe monotônicas e clamps.
- `battle-campaign-protagonist`: verifica início no estágio 0, checkpoint de chefe serializa o capítulo e restaura-o junto com o snapshot do protagonista.
- O portão da fase deve executar build completo, enumerar todos os testes, executar CTest integral com `DSP_ROSTER_FILTER` removido e conferir no log `Roster rendering: X/Y passed`, com `X=Y` e `Y` igual ao número atual de personagens de combate no catálogo. O resultado dos recortes (2/2) não substitui esse portão.

### Portão final da Fase C (Linux, 2026-12-23)
- `cmake --build build-linux -j"$(nproc)"`: passou; repetição final reportou `ninja: no work to do` após o build inicial completo.
- `ctest --test-dir build-linux -N`: 77 casos registrados.
- `env -u DSP_ROSTER_FILTER ctest --test-dir build-linux --output-on-failure`: 77/77 aprovados, 0 falhas/skips/Not Run, 2.611,82 s.
- `build-linux/Testing/Temporary/LastTest.log`: `Roster rendering: 250/250 passed`, 1.801,64 s. `catalog/characters` recontado: 251 JSON/IDs, 250 elegíveis; filtro ausente.
- Segunda execução integral anterior teve `herobrine-visibility-recovery` e `native-herobrine-vision` falhando na geometria/floor do item; `herobrine-visibility-recovery` passou isolado e ambos passaram 5/5 em repetição individual, sem mudança de teste/código entre execuções. A integral seguinte passou 77/77.
- Retificação de conteúdo Hospital: `nocturne-campaign-stages` confirma que Kodama, Preta, Shikigami e Hua Po estão mapeados à etapa 0, mas não exige que todos apareçam simultaneamente na banda de level 1. Integral final após a correção: **77/77** em 2.568,72 s; roster **250/250** em 1.723,55 s.

## Fase D — perfis crossover (concluída no Linux)
- Novo `nocturne-crossover-profiles`: enumera perfis sem marcador no catálogo efetivo; verifica perfil único e elegível, etapa, cinco papéis boss, Alice ambígua, cobertura completa e que cada pool continue preso à etapa.
- Critério de campanha: etapa 0 permanece somente original Nocturne; crossovers só surgem em capítulos posteriores; boss e perfil ambíguo não entram em pool normal.
- Estatísticas/skills seguem o catálogo DSP, sem alterar testes ou fichas originais. Build completo passou; `ctest -N` listou 78; integral com `DSP_ROSTER_FILTER` removido passou 78/78, 0 skips/omissões, 2.587,24 s. Roster: 250/250 em 1.751,66 s.
- Primeira integral 77/78 foi causada pelo dock XFCE obstruindo HUD do Creeper em `90-unhidden`; captura registra a causa. Teste isolado passou com painel temporariamente oculto (1/1, 37,58 s), painel foi restaurado, e segunda integral com painel temporariamente oculto passou 78/78. Nenhum teste existente alterado.

## Fase E — início de auditoria de XP
- E usa `demon-encounter-list.md` L88–110 e L882: demônios têm limiar aproximado por nível-base, thresholds de XP 10/13 e 5/9, stat point por level com viés não quantificado e Watchful 50% em reserva. Arredondamento, grupo, ownership e pesos determinísticos são decisões DSP.
- Alvos de E: `core`, `progression`, `simulation-policies`, `character-definitions`, `nocturne-compendium-revival-contract`; cobrem fronteiras, extremos, save ownership, crescimento, empate/revive, multi-level/cap, distribuição ativa e Watchful, inclusive truncamento de XP ímpar. CTest integral Linux ainda é portão obrigatório.
- Sete fixtures de apresentação (`battle-presentation-level-center`, `battle-presentation-unlock-visible/layout/skip`, `battle-arena-fade`, `battle-report-timeout-sync/click-sync`) também dependem de um level-up real. A única mudança foi pré-carregar XP parcial do fixture sintético para ficar 100 abaixo do novo limiar, preservando todas as assertions de level-up/unlock/visibilidade. Autorização explícita do usuário para testes afetados. Recorte passou 7/7; depois CTest integral passou 78/78.
- Portão integral E: Linux build completo; `ctest -N` = 78; `env -u DSP_ROSTER_FILTER ctest --test-dir build-linux --output-on-failure` = 78/78, 0 falhas/omissões, 2612,41 s. `LastTest.log`: `Roster rendering: 250/250 passed` (1785,53 s), total 250 elegíveis/251 JSONs. Painel XFCE foi ocultado durante o portão por diagnóstico ambiental anterior e restaurado depois.
- Revisar reward, thresholds, cap, ganho por nível, distribuição e persistência nos contratos atuais. Nenhum teste/fórmula E foi alterado ainda.
