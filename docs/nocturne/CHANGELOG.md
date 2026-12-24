# Changelog da reconstrução

## 2026-12-24 — Fase K concluída; revisão de stats do Demi-Fiend concluída
- O raio de batalha agora é redesenhado por cima do alvo, recortado ao corpo, com pulsos brancos breves e retorno à cor original. Adicionado teste temporal em alvo sintético e captura em Pixie GLB/Mario PNG.
- Build Linux completo passou. 80 testes não-roster foram todos aprovados individualmente em perfis Xvfb compatíveis; conflitos entre captura nativa e depth do compositor impediram um único passe dos 80. `roster-rendering` foi omitido por pedido do usuário; Windows não testado.
- Fase E revisada por pedido do usuário: Demi-Fiend foi atualizado para nível 1, 30 HP/12 MP, VIT4/MAG3; crescimento L2–L4 passou em `progression`, e starter/campaign tests passaram 4/4. Build completo Linux passou após os ajustes. Nos 80 casos fora roster, 79 passaram sem compositor e o único restante passou numa repetição com compositor; nenhum passe único 80/80 ocorreu.
- Fase L iniciada com harness de abertura usando somente Demi-Fiend + Pixie, seleção regional e recuperação reais, RNG seedado e escolha manual competente; 5/8 trajetos de quatro combates concluíram. Campanha integral permanece pendente.
- Build completo passou; CTest sem roster passou 79/80 em 794,88 s; a falha ambiental de captura (`native-item-vision`) passou 1/1 com compositor em 102,67 s. Os 80 IDs têm passe observado em perfis compatíveis. `roster-rendering` foi omitido a pedido.

## Trabalho local em andamento — grupo inicial
- Campanha nova agora prepara Demi-Fiend com Pixie aliada, adiciona os dois ao checkpoint inicial e marca a concessão para não duplicá-la. É uma decisão crossover do DSP. O build Linux passou; o teste de integração desktop foi bloqueado pela ausência de display nesta sessão.

## 2026-12-24 — Fase H concluída no escopo documentado; Fase I iniciada
- Fase H: atualização de estado após build completo e CTest 78/78 selecionados (roster omitido conforme pedido; 871,38 s).
- Fase I: teste aditivo confirma decisão legal do ator inimigo comum via `CombatAI`, com RNG determinístico, alvo adversário e habilidade própria desbloqueada.
- Teste focal `nocturne-non-weight-policy`: 1/1 aprovado em 17,34 s. Sem commit nesta atualização.

## 2026-12-24 — Início independente da Fase J
- `Service::syncWindows` passa a renderizar a forma indicada por `battleForm()` mantendo a identidade da instância de Demi-Fiend.
- Altura-alvo do mosquito: 48 px; Pixie: 72 px. Foi adicionado teste temporal/visual que compara os bounds renderizados, ainda pendente de execução em display com OpenGL.
- Build completo passou; os contratos focais `nocturne-non-weight-policy` e `nocturne-boss-catalog` passaram 2/2 após correção do alvo 48 px. A validação ampla está limitada pelo X server ausente.

## Fases corretivas A–C — 2026-12-23

- Registrada a rastreabilidade dos requisitos e das fontes existentes.
- Removidos do catálogo e de suas referências os 15 personagens selecionados; assets exclusivos correspondentes saíram do pacote. Mosquito passou a ser uma ficha auxiliar fora do elenco de combate.
- Adicionadas etapas lógicas de campanha baseadas na ordem de regiões do guia, persistidas em checkpoints e migradas para saves/checkpoints antigos.
- Build Linux passou; CTest integral passou 77/77, sem skips ou omissões. Roster ativo: 250/250 aprovados.
- Windows não testado.

## Correção de remoção B — arena obsoleta

- Removida a imagem de arena exclusiva do Mewtwo, que ficou fora do primeiro commit por não estar sob `models/` ou `catalog/`.

## Fase D — perfis crossover (concluída no Linux)

- Classificados 55 perfis sem `nocturneSource`: 49 encontros crossover nas etapas 1–7, cinco bosses em gate próprio e Alice ambígua fora dos encontros comuns. Loader valida cobertura; a auditoria detalha atributos, skills de nível-base e affinities por perfil.
- Build completo passou; CTest integral 78/78 em 2.587,24 s; roster 250/250 em 1.751,66 s. A falha de visão inicial foi reproduzida como obstrução do dock, isolado e integral passaram com painel temporariamente oculto; configuração original restaurada. Nenhum teste existente alterado.
- Fase E iniciada: revisar XP e crescimento usando as referências já presentes.

## Fase E — XP e crescimento (concluída no Linux)

- Regras de XP substituídas por limiares de diferença de nível documentados no ENC (10/13 e 5/9); removidos o fator linear sem fonte e o ×5 de chefe.
- Demônios agora usam a razão aproximada por nível-base do guia e recebem um ponto por nível via roda DSP determinística; o Demi-Fiend mantém seu ciclo de pontos. HP/SP permanecem identificados como aproximação DSP.
- Watchful concede metade da reward à reserva owned viva. `playerOwned` é persistido e inimigos são marcados ao iniciar batalha.
- Primeiro CTest integral executou 78 (71 passaram, 7 falharam por fixture sintético abaixo do limiar de XP; roster test passou em 1764,94 s). Os sete fixtures receberam apenas XP parcial preparatório, sem mudar assertions, e passaram 7/7 no recorte.
- Build completo passou; CTest integral repetido sem filtros: 78/78, 0 falhas/omissões, 2612,41 s. `Roster rendering: 250/250 passed`, 1785,53 s; catálogo ativo 250/250 entre 251 IDs únicos. Fase F iniciada pelo inventário de passivas pós-remoção.

## Fase F — início da auditoria de passivas

- Inventário pós-remoção: 419 flags em 115 skills passivas. Watchful já tinha handler de reserva; Life Aid cura após vitória. Suas flags foram retiradas em quatro e cinco perfis, respectivamente; agora há 410 flags/113 skills.
- `nocturne-skill-contract` verifica metadados reais de ambos; `core` exercita Life Aid numa vitória. O restante da Fase F permanece aberto.


### Continuação da Fase F — auditoria crítica de Might
- `Might` agora adiciona +5 pontos percentuais DSP somente ao ataque físico básico; a origem confirma escopo, não o valor. Policy pura e contrato de dados foram adicionados.
- Removido o uso incorreto do contador Press Turn para Bright/Dark Might; dez perfis agora declaram essas passivas explicitamente não suportadas enquanto Kagutsuchi não for modelado.
- Contagem atual: 356 campos não suportados/104 skill IDs no roster de caracteres; validação do build completo e testes direcionados está em andamento.
- Validação Linux deste incremento: build completo aprovado; CTest integral **78/78**, zero falhas/omissões, 2306,08 s; roster **250/250**. A Fase F continua em andamento.

### Continuação da Fase F — Boosts e máximos HP/MP
- Implementados os quatro Element Boost ×1,5 sustentados pelo guia e tiers Life/Mana +10/+20/+30%, com maior tier e arredondamento DSP; 24+32 declarações habilitadas no elenco ativo.
- Policies puras e teste de progressão cobrem gating, correspondência, tier, arredondamento, saturação e aumento do HP/MP atual ao subir de nível. Corrigidos setup do fixture e marcador Bright Might em Pale Rider após falhas dos testes novos.
- `progression` e `nocturne-skill-contract` passaram 2/2; a integral 78/78 registrada acima antecede este incremento e não o valida. Build completo final + restante dos alvos + CTest integral pendentes.


### Continuação da Fase F — Endure e Attack All
- Endure foi integrado no commit/fluxo de dano para evitar uma morte por encontro com 1 HP; Attack All altera o alvo do ataque físico básico para todos os inimigos. Nove + oito declarações foram habilitadas.
- Policies puras e contratos de catálogo cobrem gating e scope. Contagem ativa atual: 339 marcadores em 102 IDs. Build/alvos/integral após este terceiro incremento ainda pendentes.

### Continuação da Fase F — Mana Aid
- Implementada recuperação de MP após vitória para Mana Aid; Life Aid e Mana Aid independentes, Victory Cry restaura ambos integralmente. Sete perfis foram habilitados. 10% é aproximação DSP, pois os guias não quantificam Aid. Build/testes após este incremento pendentes.

### Continuação da Fase F — contra-ataques
- Counter (1×), Retaliate (1,5×), Avenge (2×) e 50% de chance passaram para o runtime; afinidade física e stages são respeitados e não há consumo de Press Turn. 21 declarações habilitadas. A primeira regressão no controller combina ataque letal, Endure e Counter. Validação final pendente.

### Fase F — habilidades e catálogo funcional (Linux)
- Thunderclap foi habilitada em seis perfis como Expel single target de 50% HP atual (precisão 85 DSP, pois “high chance” não fornece taxa); Recarmdra em quatro perfis cura HP/MP e sacrifica o usuário. Corrigida a resolução do campo de sacrifício após curas.
- Adicionada rota VFX de Stinger para efeito físico preservando a animação especial de Dante.
- Auditoria final do catálogo: 253 flags `nocturneUnsupported` em 80 IDs, todas exceções passivas agrupadas e justificadas em `PASSIVE_SKILL_AUDIT.md`.
- Build completo passou; `ctest -N` listou 78. A pedido do usuário, `roster-rendering` foi interrompido e omitido. Os 77 outros IDs distintos passaram em partições sem sobreposição: 56/56 + 20/21 no Xvfb e a exceção `native-item-vision` 1/1 no display X real; 0 falhas finais. Não equivale a CTest integral 78/78. Fase G iniciada com auditoria de afinidades passivas.

### Fase H — kit de chefe Beelzebub F
- A policy de aparição injeta Death Flies, Dekunda, Dekaja, Focus, Mazanma, Mazionga e Mazandyne apenas na batalha de chefe; Maziodyne/Megidolaon seguem a ficha base. A ficha do compêndio permanece sem Death Flies nem as ações injetadas.
- A aparição de Metatron agora também disponibiliza Dekaja/Dekunda listadas no guia sem alterar sua ficha invocável.
- Pale Rider ganhou Dragon Eye e Call Evil na aparição; a invocação de dois Loa é uma aproximação documentada e coberta por ação do controlador.
- Black Frost recebe Bufudyne no encontro, mantendo seu perfil de compêndio inalterado.
- O ordinal de aparição agora chega à policy de skills do controller; Thor inicial e posterior recebem kits separados e testados.
- Daisoujou/Mother Harlot receberam suas ações de Press Turn ausentes e Mother Harlot teve seus vitals de chefe aplicados.
- Forneus recebeu Bufu/Mabufu no perfil de encontro; Icy Death permanece sem implementação e com a ambiguidade registrada.
- Build completo após Forneus passou (39 passos); os cinco testes focados passaram 5/5 em 104,50 s. A validação CTest ampla do código mais recente segue pendente por display X indisponível.
- `nocturne-boss-catalog` passou 1/1 após cada extensão; conjunto direcionado anterior passou 5/5. Build completo passou antes da extensão final de Metatron; núcleo e alvo foram recompilados depois.
- Rebuild completo final passou (34 passos) e grupo dirigido final passou 5/5 em 104,79 s. A validação ampla fora roster não concluiu devido à ausência do servidor X acessível no ambiente.
- Rebuild completo após Thor, Daisoujou e Mother Harlot passou (34 passos); grupo dirigido 5/5 em 104,72 s. A suite ampla segue bloqueada por display ausente; roster permanece omitido por instrução.
- Tentativa de CTest fora do roster falhou por display X `:0.0` ausente e foi interrompida antes de terminar; Xvfb não pôde abrir listener porque `/tmp/.X11-unix` pertence a outro usuário. Fase H não está validada nem concluída.

### 2026-12-24 — Fase H, perfis adicionais de chefes
- Acrescentadas policies de aparição para ações documentadas de Ose, Hell Biker e Mizuchi, com contratos cobertos pelo teste aditivo de catálogo. O build (39 passos) e o teste focado (1/1) passaram. Mirage permanece pendente por falta de semântica nas referências locais.
- Suíte fora do roster executada: 42/78 aprovados, 36 abortaram por display X inacessível; nenhum teste foi alterado para contornar o bloqueio. A validação ampla permanece pendente.
- Extensão H: policies para Surt, Mada, Mot e Mitra; Mot Avenge passou a ser respeitada no runtime de contra-ataque. Build passou e regressões focadas passaram 5/5.
- Fase H: Rider summons integrados a Virtue/Power, com teste de execução via controller; build e teste focado passaram.
- Fase H: implementadas Icy Death (gelo + Freeze) e Mirage (Panic) a partir das descrições locais; build e 2 testes focados passaram.
- Fase H: Beast Eye habilitado na aparição de Matador; teste de catálogo passou.
- Noah: Aurora e Domination integradas à aparição com parâmetros aproximados documentados; build completo (116 passos) e testes focados (3/3) passaram.
- Correção H: skills de boss injetadas agora respeitam `bossPhase`; Noah Domination permanece bloqueada até a transição real. Teste determinístico passou.
- Mada Gathering convoca Pazuzu e Trumpeter Evil Melody alcança todos os inimigos na aparição de chefe; teste de execução passou.
- Quatro Oni: kits de aparição ampliados com movimentos listados na referência e cobertos no controller; teste focado passou.
- Testes H agora percorrem transições reais de Ahriman, Noah e Kagutsuchi, incluindo o gate de ações da fase 2.
- Kagutsuchi fase 2 agora expõe Dragon Eye sob gate de fase, validado junto à transição real.
- Bishamonten: kits de primeira/segunda aparição separados por ordinal e cobertos no controller.

- Fase H: Corrigida a disponibilidade de ações por aparição de Dante, Raidou e Bishamonten. Matador usa seu próprio repertório. Bullet Time mantém a animação existente.
- Fase H: A IA dos chefes documentados pode usar suporte. White, Red e Black Rider abrem com seus auxiliares quando há espaço. Chefes e auxiliares usam HP/SP máximos temporários do encontro e auxiliares do Time B ficam fora de saves e checkpoints.
- Fase H: Os quatro Riders usam seus repertórios de chefe. Soul Divide, God's Bow, Eternal Rest e Pestilence têm regressões de efeito, incluindo imunidade e pré-requisitos.
- Fase H: Moirae usam repertórios distintos em perfis individuais e na formação conjunta. Clotho cura, Lachesis dá suporte e Atropos usa magia ofensiva.
- Fase H: Arcanjos usam as ações e afinidades das aparições documentadas. O Provoke de Dante e Raidou recupera SP no encontro.
- Fase H: Bael's Bane marca a forma temporária de Demi-Fiend no motor. Phase Shift avança o ciclo local de Kagutsuchi. A representação visual da transformação fica para a Fase J.
- Fase H: reparada lacuna de Fallen Eligor: vitais de mini-chefe e habilidades/reforços da ficha local agora entram no controller. Rampage está identificado como aproximação DSP por ausência de números na referência. Teste focado passou; validação completa após a alteração está pendente.
- Fase H: Nekomata mini-chefe recebeu vitais/afinidades próprias; os dois perfis Hallel usam seus repertórios documentados sem herdar ações de outras aparições. Teste focal passou; CTest integral filtrado ainda pendente para estas mudanças.
