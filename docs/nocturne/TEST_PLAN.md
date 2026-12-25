# Plano de testes por fase

## Fase K — regressões de descarga elétrica (2026-12-24)
- `attack-effects`: instantes determinísticos de pulso ligado/desligado, segundo golpe, pixels recortados pelo corpo e restauração da cor sintética.
- `battle-lightning-contact`: captura Qt do efeito em Pixie GLB e Mario PNG, mede o brilho dentro da silhueta durante o flash e verifica retorno à luminância-base após o efeito. Comando `env QT_QPA_PLATFORM=xcb QT_OPENGL=software QT_STYLE_OVERRIDE=Fusion xvfb-run -a -s '-screen 0 1920x1080x24 +extension GLX' ctest --test-dir build-linux -R '^battle-lightning-contact$' --output-on-failure`: 1/1 aprovado, 2,18 s.
- O X11 do sandbox padrão não aceita conexão; o caso foi executado sob Xvfb com permissão de sessão. O roster não foi executado por pedido do usuário.

### Portão K posterior
- Build completo passou; `ctest -N` listou 81 (80 executados, roster omitido a pedido). Primeira integral Xvfb sem compositor: 78/80, falhas em `native-herobrine-vision` e `native-item-vision`. Segunda integral Xvfb+xfwm4 compositor: 77/80, falhas em `battle-formation-crowded`, `herobrine-visibility-recovery` e `native-herobrine-vision`.
- Falhas repetidas em perfis compatíveis: sem compositor, formação lotada + recuperação Herobrine + visão Herobrine passaram 3/3; com compositor, visão de itens passou 1/1. Portanto, os 80 testes distintos têm resultado aprovado observado, sem uma execução única 80/80 por dependência ambiental contraditória entre compositor e depth/captura.
- Nenhum teste existente foi removido, filtrado além do roster solicitado, ou enfraquecido. A alteração autorizada dos testes é aditiva (novo `battle-lightning-contact`).
- Reabertura E: testar baseline do Demi-Fiend 30/12 e cada ganho posterior com as fórmulas de HP/MP documentadas, além do save/restore e da campanha inicial com Pixie. Os quatro testes focais passaram; cobertura ampla registrada abaixo.

## Regras
Toda regra aleatória deve aceitar RNG controlável ou seed reproduzível. Testar limites, inválidos e interações. Não enfraquecer expectativas para obter aprovação; mudança deliberada de regra exige atualizar justificativa e teste. Testes do usuário registram comando, plataforma, configuração, quantidade e falhas. A apresentação visual não substitui validação da regra.

## Reabertura E — Demi-Fiend 30 HP/12 MP
- `progression`: no nível 1 exige HP 30, MP 12, VIT 4, MAG 3; após promoções sequenciais exige L2 36/15, L3 48/18 e L4 54/24 segundo as fórmulas ENC e o ciclo DSP atual.
- `campaign-starter-headless` confirma que uma nova campanha instancia o protagonista em nível 1, 30/12, junto da Pixie aliada no Time A e snapshot inicial. `battle-campaign-protagonist` verifica rollback/checkpoint; `nocturne-campaign-balance` cobre os cenários de onda existentes (não é simulação de campanha completa).
- Build completo passou (`ninja: no work to do`); os quatro casos direcionados passaram 4/4. Após o harness L, CTest Xvfb tentou todos os 80 casos fora roster: 79/80 passaram (794,88 s). `native-item-vision` falhou sem compositor por captura translúcida; com Xvfb + `xfwm4 --compositor=on`, passou 1/1 (102,67 s). Todos os 80 IDs distintos têm passe observado, mas não há uma execução única 80/80. O lote não escalado falhou 37/80 por perda de conexão X; o lote autorizado foi estável. Roster omitido conforme pedido. Windows não testado.

## Regressão de grupo inicial (incremento atual)

- `battle-campaign-protagonist` verifica Demi-Fiend e Pixie vivos no início, Pixie atribuída ao Time A, disponibilidade inicial somente dos dois, checkpoint contendo Pixie e restauração da aliada após derrota do protagonista.
- `campaign-starter-headless` exercita `initializeCampaign()` sem abrir overlays GL; com `QT_QPA_PLATFORM=offscreen`, passou e cobre a equipe, Time A, checkpoint inicial e segunda inicialização sem duplicação.
- `nocturne-non-weight-policy` inclui chamada da IA para ID inexistente e exige fallback `pass` sem acessar índices inválidos.
- `battle-campaign-protagonist` foi tentado com tema GTK normal e não conectou a `:0.0`; sem sandbox de socket, offscreen chegou a `DSP_STARTUP ready` e depois terminou em segfault ao destruir `QOpenGLWidget` sem contexto. Assim, asserções de rollback/arrasto do teste desktop seguem sem validação nesta sessão. Nenhuma asserção foi removida ou reduzida.

## Fase L — harness seedado (início)
- `nocturne-campaign-balance` usa Demi-Fiend + Pixie como estado inicial real, sem Jack Frost bloqueado. Seleciona inimigos por `encounterSpecies`/`encounterParty` em etapa 0, escolhe opções manuais válidas pela ficha/nível (power × affinity; Dia se HP de aliado <65%) e executa recuperação real de 120 s via `simulation::recover` após vitória.
- Resultado observado: 5/8 trajetos de quatro encontros de abertura concluem (26 encontros). `nocturne-campaign-balance` e `nocturne-campaign-stages` passaram 2/2 no teste focal de 34,97 s; `nocturne-campaign-balance` também passou na execução ampla de 80 casos. Bosses/checkpoints e simulação integral continuam pendentes; a expectativa de pelo menos um caminho viável não foi relaxada.

| Fase | Testes a criar/estender | Critério |
|---|---|---|
| F0 baseline | CTest completo e repetição direcionada de falhas | saída e ambiente registrados; nada declarado sem log |
| F1 dados/schema | catálogo/roster; invalid minLevel, base stat, affinity, unlock, effect, target, baseAccuracy e custo; XP/save legado; aparições | concluída: schema estrutural e domínios observados cobertos; sem alegar que limites DSP são fórmulas originais |
| F2 fluxo | start/turn/target/end/cancel/report, múltiplos efeitos adiados e RNG controlado; integração desktop para relatório | concluída: invariantes reproduzíveis no core e relatório/timeout/clique verificados no desktop |
| F3 XP | limiar -1/igual, XP negativa, multi-level/cap, round-trip parcial/derrotado/legado, unlock de skill, recompensa normal e chefe X5, diferença Demi-Fiend/enemy, reserva fora da luta | validada: todos os casos direcionados e CTest integral Linux 65/65; balance de campanha permanece na F14 |
| F4 cálculos | políticas puras para dano, cura, HP cost, hit/evasion/crit, variance, hit count; alvos/controller; integração Focus/Pierce; invalid/extremos e composição | concluída após CTest integral Linux; counter explicitamente unsupported no catálogo não recebe regra inventada; reabrir se for suportado |
| F5 afinidades | tabela affinity damage/resolução, barrier/ward/Pierce, físico/híbrido, Null/Drain/Repel, multi-target e estados de ícones Press Turn | concluída após validação integral Linux; F6 em andamento |
| G-corr | Anti/Void/Drain/Repel com unlock e tier inato, Anti-Elec e Anti-Mind integrados, aliases physical/light/dark, stages Kaja/Nda separados, Dekaja/Dekunda, precisão/evasão e stack combinado | build passou; CTest particionado passou 77/77 distintos fora roster, sem falha final; `roster-rendering` omitido a pedido explícito |
| F6 statuses/buffs | max/min stage, stack, duração, limpa, imunidade, morte/troca e itens | estado e duração DSP validados; coeficientes/stacks reabertos na fase corretiva G conforme PROTAG L415–452 |
| F7 skill catalog | campos e efeitos, unlock, custo, target e rota de animação | concluída: alvo de contrato e regressões de catálogo/rotas/efeitos; CTest integral 67/67, roster 266/266 |
| F8 elenco/aparições | validador de todos os JSON; aliados vs inimigos/chefes | policy Thor/Dante cobre quatro valores HP/MP por ordinal, fallback preserva catálogo; novo teste cobre ordinal 0/1, inválido e fallback. Linux: build completo passou, CTest 68/68 (2.412,65 s), roster 266/266 (1.758,20 s), zero skip/omissão |
| F9 crossover | invariantes JSON e amostras por franquia; combate misto e saves | `nocturne-crossover-contract` percorre os 69 sem `nocturneSource`, valida contrato comum, luta Mario/Steve vs Pixie/Imp, ação física e save. Build completo; CTest integral 69/69, 2.499,71 s, roster 266/266 em 1.825,82 s. Uma falha visual transitória passou isolada e nas duas integrais seguintes |
| F10 encounters | banda Demi-Fiend, fallback esparso, nível coletivo, quantidade por fase, capacity, RNG seeded/distribuição; integração com sequências e bloqueio de boss | policy pura coberta; 120.000 rolls seed fixada, 4 bins com tolerância absoluta 700 (0,58% de N; >7 desvios-padrão esperado), e cenários boss existentes passam; campanha permanece para F14 |
| F11 compendium/save | elenco inicial só Demi-Fiend, level-44 bloqueado, protagonista Time A, Time B inválido, derrota/empate do protagonista, rollback persistido ao último chefe, revive de aliados/migração | novo `battle-campaign-protagonist` direcionado passou 1/1; suíte integral com a correção pendente |
| F12 IA comum | helper ponderado com RNG fixo; integração de recursos/tática/alvos, condições e fallback DSP; NON original sem tabelas | concluída como aproximação DSP; build passou; CTest integral 72/72, 0 falhas/skips/omissões, 2.413,65 s; roster 266/266 em 1.708,20 s; filtro ausente |
| F13 chefe IA | fallback comum para Baal Avatar/Ahriman/Noah/Kagutsuchi: ação desbloqueada, recurso, alvo; aberturas/fases/AISCR não disponíveis | `nocturne-boss-ai-fallback` passou direcionado 1/1; não cobre sequências AISCR especiais que não foram fornecidas |
| F14 balance | 32 duelos espelhados com iniciativa alternada; 8 microcampanhas × 4 encontros; ações, HP/MP e término | 16/16 vitórias no duel sample; 8/8 microcampanhas completas; 32/32 encounters; limites de escopo documentados |
| F15 aceitação | Linux integral e roster completo; Windows e manual quando disponível | Histórico anterior registrou Linux 74/74 e roster 266/266; janela atual usa 251 JSON/250 elegíveis; Windows nativo e manual pendentes |

## Ambiente atual
- Há display X11 disponível (`DISPLAY=:0.0`) e os testes desktop rodam; GTK emite avisos de temas, sem impedir a execução.
- Windows nativo não testado: ambiente Linux sem `x86_64-w64-mingw32-g++`/toolchain Windows. `wine` está presente, mas não conta como validação nativa.

## Fase corretiva F — habilidades
- Direcionados desta fase: `core`, `simulation-policies`, `nocturne-skill-contract`; cobrir catálogo real, unlock, alvos, custos, limite current-HP, counters e comportamento de sacrifício no controller.
- Recontar marcadores diretamente dos JSONs elegíveis e comparar cada ID com `PASSIVE_SKILL_AUDIT.md`; uma contagem antiga não serve como aceitação.
- Antes do resultado abaixo, build/portão integral e roster desta mudança estavam pendentes; o usuário depois autorizou omitir apenas o roster longo.

### Resultado efetivo do portão F (2026-12-23)
- Build integral passou; `ctest -N` registrou 78 testes.
- A pedido explícito do usuário, somente `roster-rendering` foi interrompido/omitido. O CTest restante foi dividido sem sobreposição: `DISPLAY=:99 env -u DSP_ROSTER_FILTER ctest --test-dir build-linux -LE 'desktop|vision' -E '^roster-rendering$' -j4 --output-on-failure` passou 56/56 em 193,01 s; `DISPLAY=:99 env -u DSP_ROSTER_FILTER ctest --test-dir build-linux -L 'desktop|vision' -E '^roster-rendering$' --output-on-failure` passou 20/21 em 348,56 s. O único restante, `native-item-vision`, falhou em Xvfb; repetido no display X real `:0.0`, passou 1/1 em 105,74 s.
- Portanto, 77/77 testes distintos não omitidos terminaram aprovados, zero falhas finais; uma omissão solicitada (roster). A contagem 77 não é aprovação de CTest integral. O roster foi observado ativo por 9m27s, sem filtro, antes da interrupção do usuário; não há linha X/Y final nesta rodada. `DSP_ROSTER_FILTER` estava ausente.
- Xvfb comum não acessa o display real; os testes visuais foram executados com escalonamento no display real quando necessário. Windows não testado.

## Fase corretiva F — habilidades do catálogo
- Após alterações de skills: build completo, enumeração CTest e `env -u DSP_ROSTER_FILTER ctest --test-dir build-linux --output-on-failure`, sem filtros ou skips; verificar `LastTest.log` e cobertura total do elenco elegível.
- Cobrir todos os handlers e declarações alterados no loader e no combate real; tabela de políticas para percentagem de HP; integrações de afinidades/counter/Endure, efeitos ativos de cura/sacrifício, custo/alvo/unlock e persistência relevante.
- Recontar `nocturneUnsupported` nos JSONs ativos e comparar cada ID com `PASSIVE_SKILL_AUDIT.md`. Nomes sem semântica de guia suficiente ficam marcados como lacuna específica; efeitos de afinidade seguem para Fase G e os kits de chefe para H.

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

## Fase H corretiva — incremento de catálogo/phase (Linux)
- Novo teste aditivo `nocturne-boss-catalog`: exige ações ativas documentadas com handler nas seis fichas de chefes/auxiliares; confere vitals das fases de Ahriman, Noah e Kagutsuchi e força um golpe letal na abertura do Ahriman através de `TeamBattleController`, verificando que a segunda fase mantém a luta.
- O mesmo teste cria um encontro real Mot vs Noah e confirma que a fase elemental inicial expõe Maragidyne e bloqueia Mazandyne na lista manual. A sequência completa de quatro rodadas ainda precisa de uma regressão adicional.
- `nocturne-boss-catalog` também confere Beast/Dragon Eye, Hell's Call, Tentacle e os ataques Almighty de Kagutsuchi, além de usar Beast Eye no controlador e verificar que os meio-ícones mantêm a vez do boss.
- Build completo e teste focal foram repetidos após a transição no runtime. A bateria integral atual desta retomada ainda deve rodar, excluindo apenas `roster-rendering` por pedido explícito recente do usuário. Essa exclusão não equivale a sucesso do roster.
- Windows não testado. Captura visual/validação manual de apresentação de fase ainda pendente.

### Fase H — vitais documentados e portão atual (2026-12-24)
- O teste afetado `nocturne-boss-appearances` agora exige Forneus/Matador e cobre valores repetidos de Thor; `nocturne-boss-catalog` cobre Forneus, Matador, Thor/Bishamonten, índice negativo, ordinal além do documentado e ausência de política para crossover. Ambos passaram 2/2, 17,22 s. A expectativa anterior que dizia Matador desconhecido foi substituída pelos HP/MP diretamente listados em ENC; as verificações de desconhecido/índice inválido continuam.
- `cmake --build build-linux -j"$(nproc)"` passou (39 alvos recompilados após `BossAppearancePolicy.h`; build incremental do teste alterado passou depois). `git diff --check` passou nos arquivos da policy e dos dois testes.
- `ctest --test-dir build-linux -N`: 79 testes. A pedido explícito, somente `roster-rendering` foi excluído. No display real, `ctest ... -E '^roster-rendering$'` terminou 77/78 em 881,95 s: `native-herobrine-vision` falhou no HUD do Creeper porque o dock XFCE cobriu a área. Captura `90-unhidden.png` registra a sobreposição; o Xvfb sem dock passou isolado 1/1 em 33,46 s.
- A execução completa em Xvfb teve `battle-formation-crowded` falhando com OpenGL `GL_DEPTH_BITS=0`; o caso passou no display real, isolado 1/1 em 25,09 s e também na integral do display real. `native-item-vision` passou com compositor ativo no Xvfb 1/1 (102,62 s) e no display real durante integral (105,76 s), cobrindo 29 itens e 329 amostras. `nocturne-boss-catalog` passou direcionado e na integral.
- Síntese sem inflar a contagem: os 78 casos diferentes fora roster tiveram ao menos uma execução aprovada, distribuídos entre ambientes; não houve uma invocação consolidada de CTest 78/78. Roster: 0 executado/0 aprovado/não contado. Windows não testado.
- O incremento seguinte integra o dado de ENC L2600: `pressTurnIconsForTeam` cobre zero, equipe comum, boss single e boss group; o cenário real `nocturne-boss-catalog` executa uma ação física de boss e exige que o mesmo chefe mantenha a segunda ação. Após esse incremento, build completo passou; `core`, `nocturne-boss-appearances`, `nocturne-boss-catalog` passaram 3/3 em 70,09 s; `git diff --check` passou nos arquivos de policy/teste. A suíte de 79 ainda precisa ser repetida para validar esse código final, omitindo apenas roster por pedido.
- **Portão final atualizado para o mesmo código:** build `cmake --build build-linux -j"$(nproc)"` encerrou com `ninja: no work to do`; `ctest --test-dir build-linux -N` listou 79; CTest com único `-E '^roster-rendering$'` passou **78/78 em 870,93 s**, sem falhas ou skips. `DSP_ROSTER_FILTER` foi removido. O caso roster foi omitido a pedido e não contado; sem linha `Roster rendering: X/Y passed`. Painel XFCE foi temporariamente auto-hide e restaurado ao estado 1 pelo trap. Windows não testado.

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
- F inicial: `nocturne-skill-contract` carrega catálogo real e confere Watchful/Life Aid nos nove perfis. `core` vence batalha real e verifica cura Life Aid. O restante dos 410 marcadores requer análise específica, sem inferir handler pela simples aceitação do loader.
- Revisar reward, thresholds, cap, ganho por nível, distribuição e persistência nos contratos atuais. Nenhum teste/fórmula E foi alterado ainda.

- F: policy pura `mightCriticalBonus` (com/sem Might, ataque básico vs skill) e contrato de catálogo para oito perfis Might funcionais e cinco Bright/ cinco Dark Might explicitamente pendentes por ausência do estado Kagutsuchi. Rodar build completo, os alvos core/simulation-policies/nocturne-skill-contract e depois CTest integral antes de fechar F.
- Incremento F validado em Linux: build completo passou (66 passos); CTest integral sem filtros 78/78 em 2306,08 s, sem skips/Not Run; `LastTest.log` confirma `Roster rendering: 250/250 passed` de 250 elegíveis/251 JSONs. Alvos dirigidos core/simulation-policies/nocturne-skill-contract: 3/3 em 52,48 s. F continua aberta; o próximo incremento deve cobrir passivas restantes e efeitos/metadados funcionais antes de nova suíte integral de portão.
- Segundo incremento F: `progression` e `nocturne-skill-contract` passaram 2/2 depois de corrigir o setup do fixture e a declaração dupla Bright/Dark de Pale Rider. Pendentes `core`/`simulation-policies`, build completo final e nova integral após alterações em Boost/máximos.

- Terceiro incremento F: testar Endure em lethal/nonlethal, bloqueio, já consumido e HP zero; testar escopo single/all para Attack All e catálogo nas 17 declarações. Alvos core, simulation-policies, skill-contract e CTest integral Linux são obrigatórios antes de fechar F.

- Quarto incremento F acrescenta teste de teto/rounding do Aid, contrato Mana Aid em todas as declarações e regressão real Life Aid já existente; testar combinação Mana Aid + Life Aid + Victory Cry se houver fixture para ela.

- Quinto incremento F: testar chance/relação Counter→Retaliate→Avenge e retorno físico real com seed 0, além de afinidade/reflexão. Depois build completo, core/simulation-policies/skill-contract e CTest integral.

### H — Death Flies
- `nocturne-boss-catalog` verifica campos da policy e fronteiras de elegibilidade, disponibilização real ao chefe Beelzebub e ausência na ficha comum; execução dirigida passou 1/1 em 17,23 s após build do alvo.
- A validação integral final da H ainda está pendente para os incrementos subsequentes; por instrução do usuário, exclui-se só `roster-rendering`, que não será contabilizado como aprovado.
- A extensão do kit Beelzebub foi recompilada em build completo (34 passos) e `nocturne-boss-catalog` passou 1/1 em 17,22 s. A tentativa de CTest fora roster abortou por ausência de `DISPLAY=:0.0`; Xvfb `:99` não conseguiu criar listener UNIX no diretório de socket gerido pelo host. Resultado integral atual: não obtido.
- Metatron: `nocturne-boss-catalog` verifica as ações listadas no guia, incluindo cleanses injetadas e Holy Wrath/Fire of Sinai existentes no nível de chefe; passou 1/1 em 17,30 s. O teste é aditivo e mantido, com fixture de boss-level explícito.
- Validação dirigida após Beelzebub + Metatron: build completo passou (34 passos); 5/5 (`core`, AI fallback, skill contract, appearances, boss catalog) passaram em 104,79 s. `git diff --check` passou. CTest amplo continua sem resultado devido à infraestrutura gráfica, não por falha de mecânica.
- Pale Rider: novo cenário verifica Dragon Eye/Call Evil na lista real e executa Call Evil pelo `TeamBattleController`, confirmando duas instâncias Loa e limite de slots; `nocturne-boss-catalog` passou 1/1 em 17,23 s. Rebuild completo final e conjunto de cinco testes ainda precisam repetir.
- Black Frost: policy e controlador confirmam Bufudyne na lista boss e ausência de alteração da skillDetails base; `nocturne-boss-catalog` passou 1/1 em 17,34 s. Repetir build completo + grupo dirigido após esse incremento.
- Thor: fixture passa appearance ordinal 0/1 ao controller e verifica kits distintos, inclusive ausência de Dragon Eye na primeira e de Mazio na posterior; `nocturne-boss-catalog` passou 1/1 em 17,31 s. Build completo/5 regressões ainda devem repetir para a nova assinatura e integração de Service.
- Daisoujou/Mother Harlot: verifica Startle/Dragon Eye em ação real, vitals de Mother Harlot e preservação do restante da ficha; `nocturne-boss-catalog` passou 1/1 em 17,31 s. Build completo e 5 regressões ainda pendentes após este incremento.
- Forneus: verifica Bufu/Mabufu na lista real de ações. Icy Death continua pendente por ambiguidade do efeito em fontes disponíveis, não por falha de build. Build completo + 5 testes dirigidos pendentes após esse novo caso.
- Revalidação após Forneus: build completo passou (39 passos); grupo dirigido de cinco passou 5/5 em 104,50 s; `git diff --check` passou. O portão CTest fora roster continua sem execução final no ambiente sem display.
- Portão após todos os incrementos H atuais: build completo passou (34 passos); grupo de cinco testes passou 5/5 em 104,72 s; `git diff --check` passou. CTest integral fora roster continua sem resultado para o código atual; tentativa abortou por display X indisponível. Não chamar esse grupo dirigido de suíte completa.

### Fase H — regressão adicional de Ose, Hell Biker e Mizuchi
- `cmake --build build-linux -j"$(nproc)"` — passou, 39 passos, 2026-12-24.
- `env -u DISPLAY -u QT_QPA_PLATFORM ctest --test-dir build-linux --output-on-failure -R '^nocturne-boss-catalog$'` — 1/1 passou em 17,20 s; inclui assertions das policies novas.
- `git diff --check -- src/BossAppearancePolicy.h tests/nocturne_boss_catalog_tests.cpp docs/nocturne` — passou sem saída.
- A suíte ampla não foi executada nesta rodada. `roster-rendering` permanece deliberadamente omitido a pedido do usuário; não contar como aprovado.

### Fase H — suíte fora do roster e restrição de display (2026-12-24)
- `ctest --test-dir build-linux -N` — listou 79 testes.
- `env -u DSP_ROSTER_FILTER ctest --test-dir build-linux --output-on-failure -E '^roster-rendering$'` — executou 78/78, 42 passaram, 36 falharam por não conseguir conectar a `:0.0`; duração total 280,84 s. Roster foi a única exclusão explícita e não foi contado como aprovado.
- Tentativa controlada `env -u DISPLAY QT_QPA_PLATFORM=offscreen QT_QPA_PLATFORMTHEME=generic QT_STYLE_OVERRIDE=Fusion ctest --test-dir build-linux --output-on-failure -R '^controlled-start$'` terminou funcionalmente reprovada (`controlled service starts`), portanto offscreen não substitui a validação desktop.
- Xvfb com transporte UNIX desabilitado e TCP habilitado também não conseguiu abrir listeners (sandbox bloqueou bind/listener). Isso é limitação do ambiente; os testes existentes permaneceram inalterados.

### Fase H — Surt, Mada, Mot e Mitra (2026-12-24)
- Build completo passou (40 passos) após policy e integração do Avenge da aparição de Mot.
- Grupo focal `^(core|nocturne-boss-catalog|nocturne-boss-ai-fallback|nocturne-skill-contract|simulation-policies)$` passou 5/5 em 104,88 s. `nocturne-boss-catalog` valida que os movimentos dos seis chefes do último incremento aparecem na ação manual do controller.
- CTest amplo fora roster foi repetido após a extensão anterior: 42/78 aprovaram, 36 abortaram por `could not connect to display :0.0`; o novo incremento foi validado pelos cinco alvos focais. O build/teste visual amplo segue bloqueado pelo display.

### Fase H — Rider summons (2026-12-24)
- Build completo passou (39 passos).
- `env -u DISPLAY -u QT_QPA_PLATFORM ctest --test-dir build-linux --output-on-failure -R '^nocturne-boss-catalog$'` passou 1/1 em 17,18 s; teste confirma disponibilidade das ações e summons de Virtue/Power.
- O resultado não substitui o CTest amplo: desktop/vision dependem de um display X acessível, indisponível ao processo atual. Roster segue omitido conforme instrução.

### Fase H — Icy Death e Mirage (2026-12-24)
- Build completo passou (39 passos).
- `env -u DISPLAY -u QT_QPA_PLATFORM ctest --test-dir build-linux --output-on-failure -R '^(core|nocturne-boss-catalog)$'` passou 2/2 em 69,98 s; `nocturne-boss-catalog` verifica a disponibilidade no controller.
- `git diff --check` passou em policy, teste e docs.
- Os 20% Freeze/30% Panic são aproximações DSP explícitas. Não se inferiu morte instantânea para Icy Death.

### Fase H — Matador (2026-12-24)
- Build completo passou (39 passos); `nocturne-boss-catalog` passou 1/1 em 17,25 s, incluindo disponibilidade de Beast Eye na aparição.
- `git diff --check` passou.

### Fase H — Noah Aurora/Domination e afinidade temporária (2026-12-24)
- Build completo: passou, 116 passos; warnings observados são avisos `nodiscard` antigos de `QFile::open` em `tests/core_tests.cpp`.
- `core`, `nocturne-boss-ai-fallback`, `nocturne-boss-catalog`: 3/3 passaram em 86,59 s.
- Contrato do catálogo verifica Aurora e Domination (gated pela fase 2) na lista efetiva de skills de Noah. CTest desktop amplo continua bloqueado pela conexão X; roster explicitamente omitido.

### Fase H — regressão de gate por fase em Noah
- Primeiro teste de integração falhou: depois de passar o limiar de HP, Domination ainda não era validada corretamente. Inspeção mostrou o caminho de skills copiadas retornando antes do gate `bossPhase`; o runtime foi corrigido.
- `cmake --build build-linux -j"$(nproc)"` passou incrementalmente após o gate.
- `env -u DISPLAY -u QT_QPA_PLATFORM ctest --test-dir build-linux --output-on-failure -R '^nocturne-boss-catalog$'` passou 1/1 em 17,25 s; a fixture determinística confirma HP fase 2 e move Domination/Aurora após a transição real.

### Fase H — Gathering e Evil Melody (2026-12-24)
- Build completo passou (39 passos); `nocturne-boss-catalog` passou 1/1 em 17,30 s.
- Teste executa Mada Gathering até criar Pazuzu e verifica Evil Melody de Trumpeter no action list do boss.
- `git diff --check` passou. A suite ampla fora roster ainda está bloqueada por display e não foi reaprovada após este incremento.

### Fase H — Quatro Oni
- Build completo passou (39 passos); `nocturne-boss-catalog` passou 1/1 em 17,25 s.
- Teste do catálogo verifica listas de ação de Kin-Ki, Sui-Ki, Fuu-Ki e Ongyo-Ki na batalha de chefe real.
- `git diff --check` passou. Potências e custos sem valor de referência são aproximações documentadas.

### Fase H — transições de Kagutsuchi e gates de fase
- `nocturne-boss-catalog` passou 1/1 em 17,35 s; verifica transições de Ahriman, Noah e Kagutsuchi por HP real. Noah Domination e Kagutsuchi Infinite Light ficam ausentes no começo e disponíveis após transição.
- Build incremental passou; `git diff --check` aplicado ao conjunto de arquivos da fase.

### Fase H — Dragon Eye de Kagutsuchi
- Build completo passou (39 passos); `core` e `nocturne-boss-catalog` passaram 2/2 em 69,32 s.
- Teste real verifica Dragon Eye e Infinite Light indisponíveis na fase inicial e disponíveis após a transição de HP.

### Fase H — aparições de Bishamonten
- Build completo passou (39 passos); `nocturne-boss-catalog` passou 1/1 em 17,26 s.
- Controller test verifica que o ordinal 0 e 1 expõem kits distintos documentados.

### Fase H — regressões de aparição, suporte e recursos máximos (2026-12-24)

- `cmake --build build-linux -j"$(nproc)"` passou em 72 passos na revisão com repertórios de Matador, Dante, Raidou e Bishamonten e invocação automática de White, Red e Black Rider.
- `ctest --test-dir build-linux --output-on-failure -j 3 -R '^nocturne-boss-(catalog|appearances|ai-fallback)$'` passou 3/3 em 17,35 s. O teste aditivo cobre presença e ausência de ações por aparição, seleção automática respeitando SP, invocações inimigas e máximos da segunda fase de Ahriman.
- Focal anterior, antes da correção de Provoke de Raidou, passou 2/3 em 53,19 s (`core` e `nocturne-boss-ai-fallback`). O catálogo reprovou por Provoke ausente. A correção acima não alterou a expectativa do teste.
- O portão amplo em X11 usa o build de 72 passos e exclui somente `roster-rendering`, conforme solicitação do usuário. A rodada posterior de ações especiais dos Riders tem verificação própria em build isolado.
- Build isolado Release em `/tmp/dsp-h-riders.3QnOOp` e teste `nocturne-boss-catalog` passaram (1/1, 17,43 s). A regressão verifica Soul Divide com 1.000 HP correntes, God's Bow contra alvo vulnerável e imune a Expel, Eternal Rest com e sem Sleep, Pestilence com e sem Poison e invocação de Loa. Este teste roda sem display e não interfere na sessão visual do build principal.
- Fase H Moirae. O build isolado recompilou o controlador e o teste `nocturne-boss-catalog` passou 1/1 em 17,56 s. Verifica os dois repertórios disponíveis, seleção do perfil coletivo mesmo no primeiro confronto e ações automáticas coerentes com as três funções.
- Portão do build inicial do incremento H em X11: 78/78 aprovados em 869,38 s; `roster-rendering` foi a única omissão. Registro completo em `build-linux/phase-h-ctest.log`. A sessão ampla foi executada enquanto as mudanças subsequentes eram testadas em build isolado. Os 78 passes valem para o executável anterior aos Riders completos, Moirae, arcanjos, Bael's Bane e Phase Shift.
- Isolado, arcanjos, Provoke e afinidades: `nocturne-boss-catalog` 1/1 em 17,47 s. Bael's Bane: 1/1 em 17,41 s. São validações de combate sem display.
- Build principal com Phase Shift passou em 122 passos; `core`, `nocturne-boss-catalog`, `nocturne-boss-appearances`, `nocturne-boss-ai-fallback` e `nocturne-skill-contract` passaram 5/5 em 53,92 s. A rodada seguinte de perfis e gates por corpo passou `nocturne-boss-catalog` isolado 1/1 em 17,56 s.
- `git -c core.whitespace=cr-at-eol diff --check -- CMakeLists.txt src docs/nocturne catalog tests vfx ':!catalog/characters/DemiFiend.json' ':!docs/nocturne/references/nocturne_reverse_engineering_dsp.md'` terminou sem erros. O comando reconhece os finais de linha CRLF preexistentes e não os modifica.
- Portão completo H anterior à mudança de Eligor: build Linux completo 122 passos; CTest fora `roster-rendering` executado e aprovado 78/78 (0 falhas, 0 skips, 1 omissão solicitada), 870,76 s. `native-item-vision`: 105,27 s. Essa evidência não cobre a alteração Eligor abaixo.
- Eligor: após integração do perfil e teste aditivo, build do alvo `dsp-nocturne-boss-catalog-tests` passou; `ctest --test-dir build-linux --output-on-failure -R '^nocturne-boss-catalog$'` passou 1/1 em 17,43 s. O build geral e a mesma bateria de 78 testes serão repetidos antes de concluir H.
- Portão posterior a Eligor (não cobre a mudança Nekomata/Hallel): build completo (34 passos) e CTest fora do roster 78/78 em 874,32 s, 0 falhas/0 skips/uma omissão solicitada. `native-item-vision` passou em 105,54 s. Log: `build-linux/phase-h-eligor-ctest.log`.
- Nekomata/Hallel: o build focal de `dsp-nocturne-boss-catalog-tests` passou e o teste CTest `nocturne-boss-catalog` passou 1/1 em 17,22 s. A validação completa desses deltas ainda precisa ser executada.

- **Portão final H após todos os deltas H:** build completo terminou com `ninja: no work to do`; `ctest -N` registrou 79 testes; com `DSP_ROSTER_FILTER` removido e exclusão única solicitada `-E '^roster-rendering$'`, CTest passou **78/78**, 0 falhas, 0 skips/Not Run, uma omissão, em **871,38 s**. `native-item-vision` passou em 105,45 s. Nenhum total de roster foi produzido.
- **Primeiro teste Fase I:** após o portão H, alvo `dsp-nocturne-non-weight-policy-tests` compilou; `ctest --test-dir build-linux --output-on-failure -R '^nocturne-non-weight-policy$'` passou 1/1 em 17,34 s. A nova verificação cobre uma decisão de inimigo comum e alvo/repertório legal. CTest amplo ainda pendente para alterações futuras de I.
- Depois de estender a regressão para 128 escolhas com LCG fixo e HP crítico, `nocturne-non-weight-policy` passou novamente 1/1 em 17,27 s. O teste confirma que o self-heal acessível entra na amostragem, sem exigir escolha gulosa em cada chamada.
- Portão amplo I em `:0.0`: build completo passou; `ctest -N` listou 79; comando com `DSP_ROSTER_FILTER` ausente e `-E '^roster-rendering$'` tentou 78 casos, **42 passaram e 36 falharam em 280,83 s**. 35 abortaram na inicialização Qt por `could not connect to display :0.0`; `native-herobrine-vision` não validou visão e falhou. Roster foi a única exclusão intencional.
- Alternativa `xvfb-run -a -s '-screen 0 1920x1080x24 +extension GLX'`: mesma contagem 42/78 e 36 falhas em 281,40 s, com conexão recusada a `:99`; o próprio `Xvfb` terminou sem listeners porque `/tmp/.X11-unix` não pertence a root. Não alterei permissões/ownership do host.
- Tentativa `QT_QPA_PLATFORM=offscreen` no `controlled-start` abriu Qt, mas falhou em `controlled service starts`; `rendering-smoke` deu `QOpenGLWidget: Failed to create context` e segfault. Estes não são passes funcionais.
- `QT_QPA_PLATFORM=minimalegl` no `rendering-smoke` falhou com `Could not initialize egl display`; Xvfb de sessão elevada também não foi conectável pelo cliente Qt. Nenhuma evidência visual foi produzida.
- O comando de diagnóstico `ctest -LE 'desktop|vision'` selecionou 58 casos porque `roster-rendering` não tem esses labels; portanto iniciou o roster e ele abortou imediatamente por falta de X. Não produziu linha `Roster rendering: X/Y passed`. Evitar esse filtro; usar exclusão nominal explícita quando houver display novamente.
- Fase J: após integrar `battleForm()` no `Service::syncWindows` e definir mosquito 48 px/Pixie 72 px, `cmake --build build-linux -j"$(nproc)"` passou em 24 passos. `nocturne-non-weight-policy` e `nocturne-boss-catalog` passaram 2/2 em 34,67 s depois de corrigir o valor inicial 44 (rejeitado pelo schema que exige 48–260). O comparativo visual foi compilado, mas não pôde ser executado por falta de X/OpenGL.
- `python3 tools/test_nocturne_visual_fixes.py`: 5/5 passou; `ctest --test-dir build-linux --output-on-failure -R '^nocturne-visual-assets$'`: 1/1 passou em 0,12 s. Ambos validam metadata 48<72 e auxiliary, não bounds visuais.
- A rodada completa depois de Nekomata/Hallel terminou 77/78; `herobrine-visibility-recovery` falhou uma vez na comparação da janela do item com o pixel inferior, enquanto os outros 77 passaram. Em seguida, o teste isolado passou e o mesmo teste passou 5/5 repetições antes e 5/5 depois de adicionar diagnóstico de falha condicional (sem mudar a assertion). Isso não comprova a causa nem substitui a repetição integral após a alteração. O teste usa X11 1920x1080.
# Correção de desbloqueio comum no compêndio (2026-12-24)
- Novo CTest `common-enemy-compendium` (headless/offscreen): verifica que espécies ficam bloqueadas até uma vitória comum, são registradas em ledger distinto de boss, derrota/empate não desbloqueiam, repetição não duplica, limite de nível segue valendo e snapshots de checkpoint revertem/preservam registros conforme o marco.
- `cmake --build build-linux --target dsp-desktop-tests -j"$(nproc)"`: passou após corrigir o fixture/teste.
- `ctest --test-dir build-linux --output-on-failure -R '^(common-enemy-compendium|campaign-starter-headless)$'`: passou 2/2 em 34,56 s. A suíte integral desta alteração ainda não foi executada.
- Build completo `cmake --build build-linux -j"$(nproc)"`: passou em 120 passos. Rodada focada incluindo `battle-campaign-protagonist`: 2/3 passaram; o teste desktop abortou na inicialização do Qt antes das assertions (`could not connect to display :0.0`). Não é contabilizado como falha funcional nem como aprovado; repetição no display do usuário segue pendente. `git diff --check` passou.

## Investigação de zerabilidade integral (2026-12-24)
- `ctest --test-dir build-linux --output-on-failure -R '^nocturne-campaign-balance$'`: 1/1 passou em 17,65 s.
- Execução direta `build-linux/dsp-nocturne-campaign-balance-tests`: 32 batalhas simétricas, 15 vitórias Time A / 17 Time B. Oito micro-campanhas usam somente os quatro encontros iniciais; 5 completaram, 3 perderam. Seed decimal 49667 (`0xc203`) perdeu no wave 3 contra Kodama; 50181 (`0xc405`) e 50952 (`0xc708`) perderam no wave 0 contra Kodama.
- Limite: nenhum caminho de chefes até Kagutsuchi foi simulado por esse teste, portanto não afirmar que a campanha completa é zerável. A próxima cobertura necessária é uma campanha ponta a ponta reproduzível, com progressão real.

## Fase L — documentação e rota contínua
- `BOSS_PROGRESSION.md` deve manter uma linha por entrada de `Service::bossEncounters`, fonte/linha por espécie, nível de jogador separado de species/boss level, contexto solo/Hard e nível desconhecido explícito. Confirmar contagem de 60 contra o runtime.
- O harness de campanha usa o controller/Service/catálogo/checkpoint de produção, seed fixa, Demi-Fiend L1 30 HP/12 SP + Pixie inicial, 3 aliados no máximo e recrutamento por ledger de vitória. Nenhum membro artificial, nível ou skill bloqueada.
- Diagnóstico por trecho: no máximo 100 batalhas comuns e 10 tentativas por chefe, sem ampliar limite; guardar ações, XP líquida/persistente, roster, níveis, perdas/causa. Só após trechos validados aceitar três testes de rota até Kagutsuchi.
- Primeira execução observada antes da correção de cura: CTest seed1 1/1 falhou por orçamento em 26,97 s: 78 comuns, 77 vitórias comuns, 10 tentativas Forneus, 11 KOs de Demi-Fiend, 0 chefes. Não foi falha ambiental; Qt iniciou/renderizou e o contrato do próprio harness reportou limite. O código agora adiciona prioridade de cura ao protagonista e logs por tentativa; essa revisão ainda não tem build/teste observado.
- Portão final continua sendo build completo e CTest fora somente `roster-rendering`; enquanto isso, nenhum resultado anterior prova a rota até Kagutsuchi. O roster permanece excluído por autorização prévia, não contado como passe. Windows permanece não testado.

### Checkpoint v2 e estratégia da rota (2026-12-24)
- `campaign-checkpoint-recovery` (alteração explicitamente autorizada) verifica cópia byte a byte, preservação de preferências, DF L1/30 HP/12 SP + Pixie, rollback de estados, aliado exorcizado, unlock posterior revertido, pending item, stage, equipe e sightings. Também exige rejeição atômica de versão desconhecida, snapshot incompleto, stage ausente e team inválido.
- `core` (alteração explicitamente autorizada) verifica inimigo sem XP/level/stats permanentes como vencedor e como derrotado; membro `playerOwned` vencedor ainda recebe XP real.
- CMake registra três testes de rota independentes (`0x4e4f4354`, `0x13579bdf`, `0x2468ace1`). A estratégia e os registros foram modificados dentro da autorização; critérios de término em Kagutsuchi, budgets 100/10 e ownership continuam.
- Build Linux completo passou após as primeiras alterações de checkpoint v2; `ctest -N` listou 87. Nova validação focal foi iniciada depois de pequenas validações adicionais; resultado será anexado em PROGRESS ao ser observado. A rota integral ainda não passou nesta revisão.
- Diagnóstico reproduzido após as mudanças do bot: seed `0x4e4f4354` executou 10 tentativas contra Forneus e falhou com 0 vitórias antes da tentativa 11; o registro integral da tentativa mostra o Demi-Fiend KO e o boss ainda vivo. O boss permaneceu level JSON 20 e 500 HP. Não foi aplicado gate level 23, XP artificial, stat scaling ou boss nerf. Tarunda/Rakunda, Cura e party turn-order foram tentadas; a causa de progressão permanece aberta.

### Resultado integral da revisão v2 (Linux, 2026-12-24)
- Build completo: `cmake --build build-linux -j"$(nproc)"` passou.
- Inventário: `ctest --test-dir build-linux -N` listou 87 testes. Com `env -u DSP_ROSTER_FILTER ctest --test-dir build-linux --output-on-failure -E '^roster-rendering$'`, 86 foram iniciados; nenhum filtro adicional, skip ou interrupção. Resultado: **44 Passed, 42 Failed, 0 Skipped/Not Run**, duração **406,99 s**. `roster-rendering` foi a única exclusão autorizada e não é aprovado/contado.
- Passes relevantes: `core` e `campaign-checkpoint-recovery`; o último verificou o formato v2 e rollback ampliado em fixture isolada. O histórico completo está em `build-linux/Testing/Temporary/LastTest.log`.
- Falhas de ambiente: executáveis Qt/XCB não conectaram a `:0.0`; `campaign-summon-contract` tentou `:113`, onde o servidor de Xvfb não iniciou. Offscreen não fornece contexto GL para esse teste. `native-herobrine-vision` terminou `DSP exit=-6`, logo seus checkpoints visuais não foram validados.
- Falhas de comportamento: `common-enemy-compendium` usa HP=0 direto sem marcar a morte via controlador; uma autorização separada foi pedida para atualizar apenas esse teste. Três rotas até Kagutsuchi excederam 10 tentativas em Forneus com 0 vitórias, Demi-Fiend KO e 0 chefes concluídos. Os critérios finais de rota continuam intactos e pendentes.
- Não considerar o total CTest aprovado. Windows não testado. A validação precisa ser repetida após corrigir a rota e quando display compatível permitir os alvos de desktop/vision.
