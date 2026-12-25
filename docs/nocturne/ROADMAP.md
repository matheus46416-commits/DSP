# Roadmap definitivo — batalha, progressão e balanceamento DSP

## Incremento em curso — grupo inicial solicitado pelo usuário

- [x] Implementar Pixie como aliada inicial somente no começo de campanha, com checkpoint e trava persistente contra concessões repetidas.
- [x] Acrescentar verificações de equipe inicial e restauração ao teste de campanha existente, preservando suas verificações anteriores.
- [ ] Executar `battle-campaign-protagonist` em sessão gráfica funcional e validar startup/rollback. `campaign-starter-headless` valida a inicialização sem GL; a regressão desktop completa ainda depende de display/OpenGL.
- [ ] Continuar a auditoria da IA comum (Fase I) e as demais fases corretivas sem alegar validação da integração pendente.
- [x] Corrigir registro de inimigos comuns derrotados no compêndio: ledger persistente, apenas em vitória, sem bypass de nível, rollback/persistência via checkpoint e migração legada; teste aditivo `common-enemy-compendium`.
- [ ] Completar a validação integral pendente da Fase L; esta correção não fecha a fase nem demonstra a campanha completa.
- [ ] Construir/validar simulação de campanha de ponta a ponta até Kagutsuchi. O atual `nocturne-campaign-balance` cobre só quatro encontros iniciais: 5/8 seeds chegaram ao fim do micro-recorte e 3 perderam; não é prova de zerabilidade.

Roadmap baseado no brief do usuário e nos pontos de entrada realmente verificados. Não pressupõe que um campo JSON esteja ativo no runtime sem rastrear o uso. Nenhum procedimento de engenharia reversa novo será feito. As fontes fornecidas são primárias para regras gerais; engenharia reversa já existente complementa principalmente IA.

## Fase 0 — Inventário e baseline (concluída; display disponível nesta retomada)
- Confirmar branch/HEAD, documentos e estrutura de código.
- Mapear `TeamBattleController`, `Service`, catálogo e suites de testes.
- Registrar baseline local Linux/Windows com logs.
- Rastrear fatos, observações, incertezas e decisões próprias.
**Pronto quando:** mapa estático validado, baseline histórico registrado e dependências documentadas. Código não muda nesta fase.

## Fase 1 — Especificação de dados/regras e contratos (concluída)
- Auditar schema `catalog/demons.json`, `skillDetails`, afinidades, progressão e saves existentes.
- Definir contratos para XP, habilidades, status, afinidades e resultado da batalha; preservar IDs e JSON quando possível.
- Diferenciar stats de aliado, inimigo, chefe e aparições.
- Anotar para cada regra fonte e confiança em MECHANICS/SOURCES/DECISIONS.
**Testes:** schema válido/inválido, round-trip atual e migração compatível.
**Pronto quando:** toda regra que será implementada tem unidade, arredondamento, limites e caso de teste definidos.

## Fase 2 — Refatoração/test harness de regras (concluída)
- Rastrear métodos públicos/privados de `TeamBattleController` em `src/Core.h/.cpp`, o avanço de `ServiceCombat.cpp` e tick de `ServiceSimulation.cpp`.
- Isolar cálculo puro de combate da apresentação adiada e do fluxo de arena, sem reescrever controlador inteiro.
- Usar RNG já injetável no controlador; adicionar interface reproduzível onde necessário.
**Testes:** start, step, alvo, fim/cancelamento, dano adiado, relatório e transições de turno.
**Pronto quando:** cenários críticos reproduzem resultados e continuam compatíveis com integração desktop. Cobertura entregue: start/rejeições, escolha manual de alvo, turno/Press Turn, dano adiado para todos os efeitos visuais da área, cancelamento que finaliza dano já resolvido, resultado/relatório e integração com apresentação. O controller recebe RNG injetado; efeitos visuais entram e saem por callbacks, sem dependência de widget no motor de regras.

## Fase 3 — Atributos e progressão de XP (concluída em Linux)
- Projetar curva, XP de inimigos, influência do level-difference, distribuição ativa/inativa e diferenças protagonista/demônios conforme docs. Primeiro passo atual: fator DSP explícito de 5% por nível de diferença, limitado a 25–200%, com testes de fronteira.
- Substituir vitória=>nível por XP acumulada; permitir multi-level, crescimento de stats, desbloqueio de skills e save.
- Preservar limitações úteis existentes, decidir explicitamente caps e recuperação.
**Testes:** XP antes/no/depois do limiar, vários níveis, cap, diferentes tipos de membro, unlocks e save/restore.
**Pronto quando:** nenhum caminho de vitória concede nível arbitrariamente; XP é persistente. Entregue: recompensa normal por média de derrotados, fator DSP de diferença de nível, mesmos pontos de XP para sobreviventes ativos, nenhum XP para reserva fora da luta, chefe x5, multi-level/cap/stats/unlocks e save legado/atual. Correção de campanha: derrota do Demi-Fiend restaura o checkpoint e descarta progressão posterior; critérios reabertos com teste `battle-campaign-protagonist`. CTest integral Linux passou 65/65; Windows não testado.

> O parágrafo acima é o registro histórico da primeira Fase 3 e foi substituído quanto a XP/crescimento pela Fase corretiva E abaixo. O fator linear 5%, o chefe ×5 e a distribuição sem Watchful não são mais regras atuais.

## Fase 4 — Fórmulas de ações (concluída no Linux)
Policies puras cobrem custo HP, cura, hit chance, crítico, multi-hit, variação e dano composto; os seletores de alvo permanecem no controller, testados por alvos válidos/manuais e escopo em área. O cálculo integrado preserva a regra DSP anterior, incluindo dano por atributos, proteção, affinity, Focus, segundo elemento, variação, crítico, berserk e estágio defensivo. Pierce e dano físico-híbrido já têm regressões de resist/null/drain/repel. Skills marcadas `nocturneUnsupported` como `counter` continuam declaradamente sem handler; não há efeito ativo de counter a integrar sem mudar o contrato/catalogo e sem regra de referência rastreável.
**Testes:** tabela pura para limites, arredondamento, extremos, modificadores compostos; RNG injetado no controller; integrações core/ataques.
**Pronto quando:** fórmulas existentes são testáveis sem renderização e arredondamentos ficam explícitos. CTest integral Linux deve passar; Windows segue não testado.

## Fase 5 — Afinidades e Press Turn (concluída em Linux)
- Policy pura de resolução de prioridade preserva a ordem observada: barrier → ward → Pierce elegível. Barrier produz repel; ward sobrepõe o resultado para null; Pierce converte resist/null/drain em normal apenas para dano físico/híbrido e continua sem atravessar repel. Almighty não aciona as barreiras.
- Multiplicador: weak 1.5; resist 0.5 exceto `ignoreResistance`; normal 1. Null é bloqueio de fluxo, repel reflete e termina fase, drain cura e aplica penalty. Efeitos de affinity elemental especial e passivas de defesa continuam em `TeamBattleController::affinity`.
- `PressTurnSystem` não teve transições substituídas. O policy combina o outcome mais severo na resolução multi-target/hits; tabelas testam transições validas e integração com weak/reflection/null/drain/miss/critical. Sem fonte local que confirme a tabela exata de ícones, números/combinações continuam política DSP preservada do core.
**Pronto quando:** regra e transições especificadas/testadas, tabela de afinidade cobre escopo e suite Linux integral passa. CTest final desta retomada: 65/65 aprovados, 0 falhas/omissões, 2.404,16 s; roster 266/266 (log `build-linux/Testing/Temporary/LastTest.log`). Windows não testado.

## Fase 6 — Buffs, debuffs e estados (concluída no Linux)
- Helpers puros e compartilhados cobrem soma saturada de stage, cap -4..+4, multiplicador e duração DSP de condições; integrações aplicam os helpers a buffs de equipe, evasão/defesa pessoais, dano, itens, status, sleep autoaplicado e berserk.
- Stages empilham até o cap. Dekaja (`clearPositive`) remove bônus do oponente; Dekunda (`clearNegative`) remove penalidades dos aliados. War Cry, Fog Breath, Taunt e Debilitate usam os mesmos stages. Os skillDetails e itens locais não declaram duração numérica de stage, então eles duram até limpeza ou fim da batalha; o guia geral só corrobora que buffs podem precisar de renovação.
- Status expira após a ação completa do portador. Um estado de um turno ainda bloqueia/desvia a ação e poison aplica seu tick antes de remover. Poison/sleep usam 3–9 turnos do RNG injetado; absence=2, curse/berserk=3, panic/charm=2, stone indefinido até remoção e os demais estados um turno, salvo duração própria de item.
- Imunidades e weak/resist/null de estado usam affinity específica, grupos mind/nerve e passiva `pulso de ferro`; `cleanse` remove estados listados no detalhe. Itens de stage usam soma saturada e o mesmo cap. `start` limpa o estado do encontro anterior.
**Testes:** alvo independente `nocturne-phase6-policies` cobre limites/extremos de stage, multiplicador, durações e poison integrado de um turno; `core` cobre escopo/refresh de condições e comportamento fora da batalha.
**Pronto quando:** condições e modificadores permanecem limitados ao encontro e expiram/limpam segundo os contratos DSP; timer de stage sem dado ou fonte verificável não é inventado.

## Fase 7 — Catálogo de habilidades e animações (concluída no Linux)
- Auditar campos reais: id/nome, tipo/elemento, potência, custo, alvo, hit/crit, hits, efeito/status, chance/unlock e animação.
- Preservar nomes/rotas que dão suporte aos personagens. Sem Magatama.
**Testes:** validar todas as skills e referências, aliases, unlock, animação e efeitos.
**Entregue:** loader rejeita efeito não suportado e `nocturneUnsupported` em habilidade ativa; 419 passivas marcadas seguem explícitas. A auditoria de catálogo, unlocks, efeitos declarados, rotas/animações e o alvo novo de contrato passaram nos testes direcionados; a suíte integral Linux passou 67/67. IDs e animações existentes foram preservados.
**Pronto quando:** entradas são executáveis ou exceções têm diagnóstico e teste. Counter e demais passivas marcadas são exceções intencionais documentadas, não regras originais implementadas.

## Fase 8 — Elenco SMT Nocturne e progressão (concluída no escopo das fontes disponíveis)
- Revisar fichas comuns, versões inimigas/chefes e múltiplas aparições; validar níveis/atributos/skills/afinidades.
- Confrontar números dos docs e marcar divergências.
**Testes:** auditoria do catálogo todo e cenários representativos de progressão/chefe.
**Inventário confirmado:** 266 arquivos ativos; 197 declaram `nocturneSource` (177 `compendium`, 15 `internal_boss`, 4 `internal_auxiliary`, 1 `protagonist_existing`), e 69 não têm essa referência. `minLevel` dessas 197 fichas vai de 1 a 99. As categorias registram proveniência declarada, não provam fidelidade. O catálogo inteiro permanece sujeito aos contratos JSON já cobertos por `character-definitions`, `catalog-audit` e `nocturne-roster`.
**Confrontos disponíveis:** BEST lista Pixie inimiga no level 2, igual à ficha DSP `minLevel: 2`. BEST não informa level do boss Matador (`?`); a ficha DSP level 30 é `compendium`, não confirmação de boss. ENC diferencia Thor (HP/MP 2000/3000 e 8000/3000) e Dante (2400/3000 e 5000/3000); policy e integração usam os dois perfis de vitals por ordinal de aparição. Nenhum level é derivado desses HP.
**Limite registrado:** os guias disponíveis não apresentam fichas completas por aparição para todo o elenco, nem base uniforme para provar todos os stats/skills DSP. Valores sem confronto específico permanecem DSP e documentados; não são rotulados como originais. Mudanças de elenco amplo aguardam dado rastreável, em vez de inventar correções.
**Pronto quando:** perfis observáveis no catálogo são inventariados, divergências suportadas são corrigidas ou justificadas, perfis distintos com dado suficiente têm representação e teste. Cumprido com a policy Thor/Dante e regressões de catálogo existentes; Windows não validado.

## Fase 9 — Crossovers (concluída em Linux)
- Adaptar todos a XP, stats, afinidades, skills e regras compartilhadas; equivalentes Nocturne são referência possível, não conversão automática.
- Preservar identidade e animações, sem inflar artificialmente.
**Testes:** invariantes de catálogo, amostras por franquia, combate misto, save e simulação.
**Entregue:** novo teste percorre os 69 JSON sem `nocturneSource`, verifica stats/affinities/skills e contrato de progressão comuns, inicia batalha mista Mario/Steve vs Pixie/Imp, escolhe ação física e confirma identidade/HP no round-trip do save. O catálogo geral continua coberto pelos contratos existentes. Sem guias crossover rastreáveis, a decisão D-026 preserva níveis/kits DSP e elimina tuning ou proteção oculta por franquia.
**Pronto quando:** todos usam o contrato comum e exceções têm motivo. Cumprido no runtime atual e nos invariantes exercitados; Windows não testado.

### Fase D corretiva — perfis e colocação dos remanescentes (concluída)
- Recontar somente perfis independentes após a remoção e distinguir ausência de `nocturneSource` de evidência de crossover.
- Registrar papel de combate, perfil base, skills desbloqueadas no nível-base, afinidades e papel de chefe. Não reescalar ficha original do Nocturne sem referência.
- Colocar perfis crossover nas etapas após o Hospital; reservar a abertura aos encontros originais do Nocturne. Chefes crossover e proveniência ambígua não entram no pool comum.
- Dados locais disponíveis para crossover são valores DSP, não fontes canônicas de franquia; critérios de colocação devem ser decisão DSP explícita.
- Teste aditivo `nocturne-crossover-profiles`: cobertura fechada dos perfis sem marcador, unicidade, roles de chefe/ambíguo, gates de etapa e integração do catálogo.
- Validação Linux: build completo `cmake --build build-linux -j"$(nproc)"` passou; `ctest --test-dir build-linux -N` listou 78; `env -u DSP_ROSTER_FILTER ctest --test-dir build-linux --output-on-failure` passou **78/78**, zero falhas/skips/Not Run, em **2.587,24 s**. `LastTest.log`: `Roster rendering: 250/250 passed` em 1.751,66 s.
- A primeira integral teve 77/78 por `native-herobrine-vision`: captura revelou dock XFCE sobre o HUD do Creeper. O teste passou isolado 1/1 com o painel em ocultação automática temporária e a repetição integral passou; valor original do painel foi restaurado a 1. Nenhum teste foi modificado na Fase D.
- **Concluída; commit/push D pendente de criação imediata.** Windows não testado.
**Validação Linux final:** build completo após o alvo crossover passou; `ctest -N` contou 69 e `env -u DSP_ROSTER_FILTER ctest --test-dir build-linux --output-on-failure` passou 69/69, 0 falhas, skips ou omissões, em 2.499,71 s. `roster-rendering` aprovou 266/266 em 1.825,82 s. Uma execução anterior teve falha transitória de `revive-no-summon`; o teste existente passou isolado, no par com `rendering-smoke` e nas duas integrais seguintes. Windows não testado.

## Fase 10 — Encontros, campanha e bosses (concluída em Linux com aproximações DSP)
- Espécie: banda do level Demi-Fiend -8/+3 e fallback ao mais próximo, sem ler composição da equipe.
- Quantidade: policy pura por faixas de level (níveis 1–25: 1; 26–50: 2; 51–75: 3; 76–99: 4), limitada por slots globais.
- Força coletiva: soma de níveis inimigos limitada a `DF level × requested count`; fallback esparso para uma espécie válida mais próxima se nenhuma cabe. Serviço seleciona até quatro aliados e summons em equipe adversária separada.
- Progressão de campanha não tem geografia no DSP. Level é proxy e `bossUnlocks` filtra bosses aleatórios bloqueados. Sequências e vitórias de boss permanecem integradas aos cenários desktop já existentes.
- Não se inspeciona composição, atributos ou afinidades do jogador para proteger a luta ou escolher inimigos; fraquezas e resistências permanecem dados de combate. Isso evita adaptação oculta favorável ao jogador.
**Aproximação:** curva de quantidade e orçamento coletivo são decisões DSP, sem odds equivalentes confirmadas nos guias. Precisam de simulação de campanha F14. Ausência de mapa/região DSP impede usar localizações do guia; não se inventa uma região.
**Testes:** policy cobre extremos, fallback, orçamento e RNG bounded; 120.000 amostras com seed fixa ficaram dentro da tolerância absoluta 700. Cenários existentes de progressão e bosses também passaram. Build completo final passou; CTest integral após a implementação final: **70/70**, 0 falhas/skips/omissões, 2.869,85 s. `roster-rendering` 266/266 em 2.158,45 s.
**Pronto quando:** política não usa composição para escolher inimigos/quantidade, não produz grupo vazio com pool válido e mantém bloqueios/sequências de boss. Cumprido no runtime DSP. A falta de região/campanha espacial conectada e a curva aproximada seguem explícitas para a F14. Windows não testado.

## Fase 11 — Compêndio, morte/revive e persistência (concluída em Linux; correção de campanha validada)
- Campanha nova inicia com Demi-Fiend e Pixie; o protagonista é obrigatório no Time A, não pode ir ao Time B, ser duplicado ou exorcizado manualmente. Pixie é a exceção explícita de aliada inicial do DSP. Outros summons comuns exigem checkpoint de chefe e nível-base até o nível atual do protagonista; chefe exige unlock.
- Saves preservam aliados derrotados com HP 0. `DemonManager::revive` mantém a regra anterior para aliados; o Demi-Fiend derrotado restaura o snapshot persistido do último chefe vencido, incluindo roster vivo e progresso de chefe desse ponto.
- Revive em batalha mantém nova ID após exorcismo visual e copia progressão; revive por interação exige slot e copia level, XP, MP e charged state. Nenhuma fusão.
- Testes independentes cobrem disponibilidade, Time A obrigatório, Time B inválido, ficha nível 44 bloqueada, rollback de XP/roster e progresso de chefe. A suíte integral após esta correção ainda está pendente.
**Validação Linux:** após a correção de campanha e os ajustes autorizados nos fixtures conflitantes, build completo passou; `ctest -N` listou 75 testes; `env -u DSP_ROSTER_FILTER ctest --test-dir build-linux --output-on-failure` passou 75/75, 0 falhas/skips/Not Run, em 2.571,97 s. `roster-rendering` passou 266/266 em 1.762,62 s e o catálogo ativo contém 266 JSON. Windows não testado.

## Fase 12 — IA inimigos comuns (concluída como aproximação DSP; NON exato indisponível)
- Runtime avalia candidatos por custo, HP/MP, status, afinidade, stages, efeito, tática attack/support e fallback pass; seleciona por pesos derivados dos scores e RNG do encontro.
- Novo teste independente `nocturne-non-weight-policy` cobre fronteiras, pesos inválidos, entradas duplicadas, proporção 1:3 em 120.000 amostras com seed fixa (±700, cerca de 4,7 desvios-padrão) e integração DSP com RNG reproduzível, skills sem MP e tática attack contra cura.
- O relatório não contém pares de condição/Ação, tabelas de peso, ordem de tabela, seletores ou fallback executáveis NON. A escolha DSP score-weighted é fallback próprio documentado por D-029 e não alegação de equivalência.
**Aceitação DSP:** seleção reprodutível, recurso/skill/tática/alvo e fallback cobertos. Build completo `cmake --build build-linux -j"$(nproc)"` passou (`ninja: no work to do`); `ctest --test-dir build-linux -N` listou 72; `env -u DSP_ROSTER_FILTER ctest --test-dir build-linux --output-on-failure` passou **72/72**, 0 falhas/skips/omissões, 2.413,65 s. A saída confirmou `roster-rendering` 266/266 em 1.708,20 s; catálogo ativo tinha 266 JSON e filtro estava ausente. Fidelidade NON permanece fora do escopo validável porque tabelas executáveis não estão disponíveis. Windows não testado.

## Fase 13 — IA chefes (concluída no escopo dos dados DSP disponíveis; AISCR específico indisponível)
- Aplicar dados existentes de abertura, fase, HP, reação, summon e seleção de alvo.
- Usar matriz AISCR já reportada; lacunas viram aproximação documentada.
- O resumo lista quatro chefes e cobertura histórica de um módulo independente, mas não inclui as sequências nem o código/catálogos; esses números não são cobertura do DSP.
**Testes:** por chefe/fase/condição, sequência, escolha de alvo e fallback.
**Entregue como fallback DSP:** catálogo confirma que as quatro fichas citadas (Baal Avatar, Ahriman, Noah e Kagutsuchi) têm apenas `physical` em `skills/skillDetails`; `CombatAI::choose` seleciona ação comum legal, sem estado especial por chefe. Teste novo `nocturne-boss-ai-fallback` inicia combate seedable contra cada ficha e verifica ação desbloqueada ou pass, custo de MP e alvo adversário vivo; passou isolado 1/1 e na suíte integral final 74/74 (2.482,64 s). O fallback não reproduz aberturas, fases, thresholds ou decisões AISCR. O relatório REV menciona protótipos independentes, mas omite sequências, thresholds e IDs; guia solo é observação comunitária, não uma tabela executável.
**Pronto quando:** fallback DSP dos quatro perfis passa contrato de ação/custo/alvo e cobertura declarada não excede os cenários exercitados. O critério de fidelidade AISCR fica adiado por artefatos ausentes (módulo/catálogos/relatórios de casos já produzidos), não por falta de engenharia reversa. Windows não testado.

## Fase 14 — Balanceamento/simulação (concluída para as rotas DSP simuláveis)
- Novo alvo `nocturne-campaign-balance` usa RNG LCG fixo. Em 32 combates 4v4 espelhados, com os mesmos quatro perfis dos dois lados e iniciativa +10 alternada (16 amostras por lado), houve 16 vitórias por lado; média de 25 ações por combate. Essa matriz verifica simetria e influência de iniciativa, não estima a taxa global de vitórias da campanha.
- O mesmo alvo executa oito microcampanhas seedadas com Demi-Fiend/Jack Frost/Pixie contra quatro encontros consecutivos de um inimigo de faixa baixa. A policy confirma um oponente por nível Demi-Fiend baixo; **8/8** percursos concluíram **32/32** combates, média de 3 ações por encontro. HP/MP sobreviventes são agregados e limitados pelo teste.
- Não houve ajuste de dados de combate: nenhuma falha de conclusão apareceu nessa amostra, então mudar stats/odds sem nova evidência seria arbitrário. O teste registra custo/duração (ações), sobrevivência e um caminho zerável sob o runtime atual.
- Limite: isso cobre microcampanha de early game e combates simétricos, não a campanha inteira, economia de itens/loja, todos os chefes ou toda a curva até level 99. O DSP não oferece uma rota de campanha simulável de ponta a ponta no harness atual; F13 também não tem AISCR executável. Não afirmar balanceamento integral de campanha.
**Pronto no escopo exercitável:** as amostras fixas concluem e não apresentam viés de lado quando iniciativa é alternada; lacunas amplas ficam explícitas e são classificadas no F15.

## Fase 15 — Aceitação multiplataforma (Linux concluído; Windows bloqueado)
- Linux, 2026-12-22: build integral passou (111 passos); CTest enumerou 74 e executou todos, **74/74 aprovados**, 0 falhas/skips/omissões, 2.482,64 s. Roster integral: `266/266 passed`; catálogo ativo tem 266 fichas; `DSP_ROSTER_FILTER` ausente.
- Uma integral anterior de 73 testes teve falha isolada em `herobrine-visibility-recovery` ao verificar a posição do item. A repetição isolada passou e a integral final aprovou o mesmo teste; nenhuma expectativa foi modificada.
- Windows nativo e validação manual de usuário não foram executados neste ambiente. `wine` existe, mas não há `x86_64-w64-mingw32-g++` ou toolchain Windows; não é possível produzir/validar aqui um build nativo. Os contratos/build compartilhados foram validados apenas em Linux.
**Estado:** checklist Linux aprovado. F15 e roadmap global permanecem incompletos até validação nativa Windows e inspeção manual em ambiente correspondente.

## Portões
Cada fase exige documentação, testes específicos, regressões relevantes, log local analisado e update de PROGRESS. Mudança de teste só quando comportamento anterior foi deliberadamente substituído e motivo foi anotado. IA não alega compilação/teste local sem evidência do comando.

## Trilha corretiva A–L (reaberta por rejeição explícita de aceitação)

As fases históricas acima descrevem implementações/evidências anteriores. Elas não satisfazem automaticamente os novos critérios do usuário. Não alterar a sequência do brief; cada fase deve passar build, CTest integral e validação visual/roster aplicável sem falhas. Testes existentes seguem protegidos; o usuário autorizou atualizar apenas casos diretamente dependentes dos 15 IDs.

| Fase | Critério corretivo resumido | Evidência disponível/pendência | Estado |
|---|---|---|---|
| A | Matriz requisitos-fontes-código-testes e inventário de fontes, dependências, modelos e regressões | Matriz inicial criada; referências e áreas de código correlacionadas. Revisão integrada validada no portão B | Concluída em 2026-12-23 |
| B | Remover funcionalmente os 15 IDs, migrar saves/checkpoints, preservar assets compartilhados e nenhum personagem extra | 15 removidos; Mosca auxiliar; migração/whitelist cobertas; CTest 76/76 e roster 250/250 | Concluída em 2026-12-23 |
| C | Campanha por etapas na ordem geográfica documentada, sem mapa, encontros originais preservados | Pool regional externo, filtro de etapa antes do level, transições por marcos Nocturne e checkpoint/save cobertos; build + CTest 77/77 e roster 250/250 | Concluída em 2026-12-23 (Linux) |
| D | Perfil/eligibilidade dos remanescentes e crossovers, separando combate, chefe, variante e auxiliar | Auditoria de 55 perfis sem `nocturneSource`; 49 etapas 1–7, cinco boss roles, uma proveniência ambígua; 78/78 e roster 250/250 | Concluída no Linux (2026-12-23) |
| E | XP/stats usando referências melhores que a curva DSP existente | Limiares ENC e ownership/Watchful; Demi-Fiend nível 1 30 HP/12 MP, VIT4/MAG3; fórmulas confirmadas e crescimento L1–L4 coberto | Correção implementada; build e quatro testes direcionados passaram. Todos os 80 IDs CTest fora roster tiveram passe observado em perfis X11 compatíveis; 79/80 passaram sem compositor e `native-item-vision` passou numa repetição com compositor. Não houve passe único 80/80; roster omitido a pedido |
| F | Skills/fórmulas funcionais cobertas, incluindo passivas relevantes | Counter/Retaliate/Avenge, passivas, Dante, cleanses, Prayer, Trumpeter, Stinger, Thunderclap e Recarmdra; 253 marcadores/80 IDs restantes classificados em `PASSIVE_SKILL_AUDIT.md`. Build completo passou; CTest particionado aprovou os 77 testes distintos executados, 0 falhas finais. `roster-rendering` foi interrompido/omitido por pedido explícito do usuário e não valida roster nesta fase | Concluída com essa omissão explícita (Linux) |
| G | Buffs, debuffs, afinidades e estados confrontados com guias | 54 declarações de passivas affinity, etapas Kaja/Nda e resolução de status integradas/testadas; 77 casos fora roster foram aprovados em Linux em execuções repartidas | Concluída em Linux com omissão explícita de `roster-rendering` |
| H | Reconstrução de chefes/aparições, kits e comportamento fundamentado | Ações, vitais, afinidades, fases e invocações documentadas foram integradas para chefes Nocturne e cruzados; inclui Eligor/Nekomata e listas separadas de Hallel. Ahriman não ganha restrição inventada para ações do jogador: nenhuma das referências locais consultadas descreve uma. AISCR executável/sequências completas não estão nas referências e não se alega paridade. Linux após os deltas: build completo sem trabalho pendente; 78/78 selecionados passaram, zero falhas/skips, uma omissão (`roster-rendering`) solicitada. | Concluída (escopo com evidência local; AISCR e um detalhe ausente registrados) |
| I | IA comum por perfil, guiada por evidência de espécies | Runtime usa scores/recursos/skills/status/afinidades/táticas e amostragem RNG injetável; teste comum cobre ator inimigo e fallback. Relatório local NON não contém pares/tabelas executáveis, logo a conclusão é apenas a aproximação DSP atual, sem equivalência original | Concluída como aproximação DSP; ver D-013/D-095 |
| J | Mosquito como modelo auxiliar, menor que Pixie; auditoria de auxiliares | Renderer usa `battleForm()` durante Bael's Bane sem trocar instância/runtime; altura capturada do GLB auxiliar é inferior a Pixie e os testes verificam elegibilidade/estado | Concluída em Linux no escopo verificável; preserva assets |
| K | Recuperar qualidade de efeitos, especialmente raio/impacto e flash localizado | Histórico confirma bolt antes da camada do alvo; redesenho pós-personagem limitado ao corpo e pulsos brancos localizados. Testes sintético temporal e captura real de GLB/PNG passaram; os 80 casos não-roster tiveram aprovação observada em configurações de display compatíveis, embora não na mesma execução | Concluída com limitação documentada de ambiente |
| L | Campanha reproduzível de Demi-Fiend L1 até Kagutsuchi; níveis/contexto de todas as aparições extraídos antes de testar | `BOSS_PROGRESSION.md` contém as 60 entradas de aparição cadastradas, fontes/linhas e lacunas; gate Forneus Lv23 e elevação por unlock removidos. Jogador automatizado tenta dispel e seleção por kit/unlock real; testes de rota receberam orçamentos 100 comuns/10 tentativas por chefe e três seeds. A validação por intervalos/rota ainda não passou | Em andamento; aguardando resultado do diagnóstico de intervalos e três rotas contínuas |

**Portão H (2026-12-24):** `ctest -N` listou 79 casos. Conforme pedido explícito, somente `roster-rendering` foi excluído. Build completo terminou com `ninja: no work to do`. Os outros **78/78** passaram na mesma execução CTest em **871,38 s**, sem falhas, skips ou Not Run; `DSP_ROSTER_FILTER` foi removido. `native-item-vision` passou em 105,45 s. Roster continua sem validação/contagem nesta retomada. H está concluída no escopo sustentado pelas referências, sem alegação de equivalência AISCR.

**Revisão E (2026-12-24):** o pedido de Demi-Fiend L1 com 30 HP/12 MP está implementado via VIT4/MAG3 nas fórmulas ENC já existentes. `progression`, `campaign-starter-headless`, `battle-campaign-protagonist` e `nocturne-campaign-balance` passaram 4/4. Build completo passou. Na validação de 80 casos fora roster, 79 passaram sem compositor e o único caso restante (`native-item-vision`) passou 1/1 em execução compatível com compositor; nenhum teste foi omitido além do roster por pedido explícito. Windows não testado.

**Início da Fase I:** `CombatAI::choose` foi auditada para ator em ambos os lados; o teste aditivo `nocturne-non-weight-policy` inicia batalha com Pixie como inimigo e confirma ação não-pass, alvo adversário válido e skill desbloqueada no repertório. O alvo focal passou 1/1 em 17,34 s após build do executável. Isso inicia I, mas não a conclui; perfil/comportamento por espécie e integração ampla ainda precisam de revisão. A suíte ampla não foi repetida após esse novo teste.

O portão acima é a última execução integral bem-sucedida, anterior ao kit Beelzebub F. Após essa mudança, build completo passou e `nocturne-boss-catalog` passou 1/1. Nova execução CTest fora roster não terminou: o servidor `:0.0` havia desaparecido, Qt abortou testes GUI e Xvfb não conseguiu abrir listener UNIX no ambiente atual. Portanto o portão completo está pendente para o código mais recente.

### Fase G corretiva — buffs, debuffs, afinidades e estados (concluída no escopo validado)
- Primeiro incremento: `affinityWithPassives` integra passivas Anti/Void/Drain/Repel desbloqueadas à affinity inata, mantendo resolução já existente de barrier, ward, Pierce e Press Turn. Foram habilitadas 54 declarações em 46 perfis.
- O segundo incremento substitui stage uniforme de 15%: Kaja e Nda ficam em contadores separados até quatro, multiplicador de ataque/magia/defesa combina +25% e −12,5%, e hit/evasion aplica razão dos fatores. Dekaja/Dekunda limpam sua categoria separadamente; status escolhe o tier mais forte entre elemento, grupo e ailment geral. Esta política precisa cumprir regressões integradas.
- Testes para tiers de affinity, unlock real de Anti-Elec/Anti-Mind, aliases, Almighty, 54 declarações, stack combinado, limites, hit chance e regressões preexistentes de status/Press Turn.
- Validação Linux: build completo passou; `ctest -N` listou 78. Os 56 casos não visuais passaram em 201,36 s; 20/20 casos restantes de desktop/vision passaram em 349,83 s. `native-item-vision` falhou somente no Xvfb (187 amostras landed) e passou repetido no display real `:0.0` em 108,29 s. Resultado distinto: **77/77 testes fora roster aprovados**, 0 falhas finais. `roster-rendering` foi omitido a pedido do usuário; nenhum resultado X/Y de roster foi obtido nesta fase. A soma observada das partições finais é 659,48 s. Windows não testado.

### Saída inicial da Fase A (2026-12-23)
- Branch/HEAD: `shared-desktop-renderer` / `f48714bc5ac97bf49930d89560c000ddb823798b`.
- Guias locais consultados: `bestiary.md`, `demon-encounter-list.md`, `experience-distribution.md`, `protagonist-skills.md`, `spell-skill-list.md`, `solo-hard-boss-behavior.md` e REV. Guia/comunidade não é fato do código.
- `catalog/characters` tem 266 JSON válidos/266 IDs distintos; os 15 IDs removidos estão em `catalog/demons.json` e cada um tem ficha individual. Inventário pós-remoção deve ser calculado, não hardcoded.
- O usuário autorizou alteração restrita aos testes diretamente dependentes dos IDs. Nenhum teste foi alterado na Fase A.
- A matriz detalha divergências confirmadas; a validação da Fase A ainda deve ser executada antes de concluir a fase.

### Implementação da Fase C (2026-12-23)
- `catalog/nocturne-encounter-stages.json` declara pools regionais Nocturne por etapa lógica; `DemonCatalog` valida IDs, elegibilidade e faixa de etapa ao carregar o catálogo de produção. Crossovers e o mosquito não entram por ausência de mapeamento; pools vazios não recorrem a candidatos globais.
- `encounterSpecies` e `encounterParty` aplicam etapa antes da banda de nível. Demi-Fiend continua sendo a única âncora de nível; formação/equipe atual não muda a etapa nem a elegibilidade.
- Vitórias/checkpoints dos marcos originais Forneus, Matador, Thor, Mizuchi, Sakahagi, Surt e Mada avançam monotonicamente a etapa; chefes crossover não avançam. `campaignStage` é persistido no checkpoint e saves/checkpoints legados derivam o estágio do chefe reconhecido ou iniciam no 0.
- Fato do guia: A05 lista encontros por região, inclusive áreas revisitadas e conteúdo opcional. Adaptação DSP: oito capítulos lógicos, sem reprodução de coordenadas, tabelas de follow-up ou odds de cada sala. Will o' Wisp e outras espécies explicitamente excluídas do catálogo importado ficam documentadas como ausentes; nenhuma espécie nova foi criada.
- Testes: alvo aditivo `nocturne-campaign-stages` e extensão do cenário autorizado `battle-campaign-protagonist`; verificam pool inicial/laterais, nível alto sem vazamento, crossover/auxiliar excluídos, seleção determinística, transição monotônica, persistência e rollback. Build completo e portão integral final passaram: CTest 77/77, roster 250/250, sem filtros, skips ou omissões (2.568,72 s).
- Depois do portão integral, D começa com auditoria dos perfis individuais; isto não significa que o elenco esteja balanceado ou que a campanha completa já tenha sido demonstrada como zerável.

### Fase H corretiva — atualização de 2026-12-24
- Policies de aparição agora incluem as ações documentadas e executáveis de Ose (Heat Wave, Sukukaja, Tetrakarn), Hell Biker (Dekunda, Hell Throttle) e Mizuchi (Dekunda, Bufu/Mabufu, Bufudyne/Mabufudyne e Glacial Blast), além dos kits registrados acima.
- Build integral e `nocturne-boss-catalog` passaram. H continua **em andamento**: restam outros chefes, contratos funcionais/gates por aparição, reconstrução de comportamento e validação ampla fora o roster omitido pelo usuário.
- Atualização H (2026-12-24): as aparições de Surt/Mada/Mot/Mitra foram adicionadas à policy e testadas por moves expostos no controller; Mot Avenge agora entra na policy de contra-ataque somente quando `skillFor` resolve a passiva da aparição. A suíte não visual/focal do incremento passou, mas os 36 abortos Qt por display mantêm H em andamento.
- Incremento adicional H: Summon Angel/Summon Soldier de White/Red Rider usam o handler de summon e produzem Virtue/Power, acompanhantes listados na fonte. Teste aditivo passa; a equivalência é adaptação DSP, não dado exato do summon original.
- Atualização H: leitura direta do bloco local `nocturne-source` permitiu implementar Icy Death (ice + Freeze secundário) e Mirage (Panic). Probabilidades são aproximações DSP; a anotação anterior de semântica indisponível fica supersedida. Build e 2 regressões focadas passaram; faltam Aurora/Domination/Phase Shift e demais lacunas de aparições.
- Matador agora expõe Beast Eye na aparição e mantém ficha comum intacta; teste focal passou. As lacunas de Noah/Kagutsuchi e a validação desktop continuam pendentes.
- Noah tem Aurora (normalização temporária DSP das fraquezas elementais dos aliados) e Domination (Charm em área na fase 2). As descrições/casos de fonte foram encontrados, mas duração/chance são aproximações. Build completo e três testes direcionados passaram; Phase Shift de Kagutsuchi continua sem semântica suficientemente fechada para escolher um efeito fiel.
- Correção de gate: `bossPhase` é respeitado também em ações injetadas pelo perfil da aparição; a regressão de Noah verifica abertura versus fase 2 em batalha real. O primeiro teste identificou a falha, que foi corrigida e o teste passou.
- Mada Gathering e Trumpeter Evil Melody agora usam handler de summon/morte em área com evidência de skillData local; Mada convoca Pazuzu de sua formação. Teste focal passou; referências/custos aproximados seguem rotulados como DSP.
- Kits de Kin-Ki/Sui-Ki/Fuu-Ki/Ongyo-Ki foram separados de seus perfis comuns e cobertos pela action list do controller. Fase H permanece parcial devido a outras aparições, Phase Shift e validação ampla de ambiente.
- A transição de fase foi exercitada para os três chefes finais com dois corpos: HP 2 muda por batalha real e ações phase-2 permanecem gated até o evento. Isso cobre Ahriman, Noah e Kagutsuchi, sem reivindicar reprodução AISCR.
- Kagutsuchi 2 recebeu Dragon Eye (phase gate 1), coberto junto a Infinite Light na transição real; teste focado passou.
- Bishamonten tem policy de skills separada entre primeira e segunda aparição (ordinais 0/1); testes de controller confirmam os conjuntos. H permanece parcial por Phase Shift e suíte desktop bloqueada.
- Repertórios exclusivos por aparição para Dante, Raidou e Bishamonten; Matador tem repertório próprio com Red Capote disponível para IA. Suporte habilitado para chefes documentados, com auxiliares temporários dos Riders. Máximos de HP/SP acompanham o perfil do encontro e as transições. As lacunas de comportamento e validação ampla de H seguem abertas.
- Os 78 testes da primeira revisão desta retomada passaram em X11 (869,38 s), com apenas `roster-rendering` excluído a pedido. Os incrementos posteriores dos Riders, Moirae, arcanjos e Bael's Bane passaram em builds isolados. Phase Shift recebeu o ciclo local do encontro, com validação em andamento. A auditoria de perfis e comportamentos restantes mantém H aberta.

### Fase L — checkpoint v2 (em validação)
- Um save antigo é preservado byte a byte em `.pre-checkpoint-v2-<UTC>.bak`; depois se inicia uma campanha limpa com valores JSON e Pixie inicial. Nenhuma campanha antiga é reconstruída ou combinada. Preferências de display, áudio e atalhos permanecem independentes.
- O formato v2 inclui roster vivo/morto, aliados exorcizados, equipes atribuídas, XP/níveis/stats, ledgers, streaks, sightings Herobrine, stage e efeitos pendentes por instância. O loader rejeita versão/campos/atribuições incompatíveis; `QSaveFile` mantém substituição atômica.
- `campaign-checkpoint-recovery` verifica backup, estado inicial, rollback de aliado ativo e exorcizado, ganho/desbloqueio posterior, pending item, stage, sightings, equipes, rejeição de versão/campos inválidos e reload. `core` verifica zero XP/level/stat growth para inimigos em vitória ou derrota.
- CMake registra três rotas independentes (seeds `0x4e4f4354`, `0x13579bdf`, `0x2468ace1`). A última tentativa diagnóstica parou dentro do orçamento contra Forneus; a campanha completa não foi aprovada. Não concluir L até corrigir causas e validar as três rotas.
