# Roadmap definitivo — batalha, progressão e balanceamento DSP

Roadmap baseado no brief do usuário e nos pontos de entrada realmente verificados. Não pressupõe que um campo JSON esteja ativo no runtime sem rastrear o uso. Nenhum procedimento de engenharia reversa novo será feito. As fontes fornecidas são primárias para regras gerais; engenharia reversa já existente complementa principalmente IA.

## Fase 0 — Inventário e baseline (atual)
- Confirmar branch/HEAD, documentos e estrutura de código.
- Mapear `TeamBattleController`, `Service`, catálogo e suites de testes.
- Registrar baseline local Linux/Windows com logs.
- Rastrear fatos, observações, incertezas e decisões próprias.
**Pronto quando:** mapa estático validado, baseline registrado e dependências documentadas. Código não muda nesta fase.

## Fase 1 — Especificação de dados/regras e contratos
- Auditar schema `catalog/demons.json`, `skillDetails`, afinidades, progressão e saves existentes.
- Definir contratos para XP, habilidades, status, afinidades e resultado da batalha; preservar IDs e JSON quando possível.
- Diferenciar stats de aliado, inimigo, chefe e aparições.
- Anotar para cada regra fonte e confiança em MECHANICS/SOURCES/DECISIONS.
**Testes:** schema válido/inválido, round-trip atual e migração compatível.
**Pronto quando:** toda regra que será implementada tem unidade, arredondamento, limites e caso de teste definidos.

## Fase 2 — Refatoração/test harness de regras
- Rastrear métodos públicos/privados de `TeamBattleController` em `src/Core.h/.cpp`, o avanço de `ServiceCombat.cpp` e tick de `ServiceSimulation.cpp`.
- Isolar cálculo puro de combate da apresentação adiada e do fluxo de arena, sem reescrever controlador inteiro.
- Usar RNG já injetável no controlador; adicionar interface reproduzível onde necessário.
**Testes:** start, step, alvo, fim/cancelamento, dano adiado, relatório e transições de turno.
**Pronto quando:** cenários críticos reproduzem resultados e continuam compatíveis com integração desktop.

## Fase 3 — Atributos e progressão de XP
- Projetar curva, XP de inimigos, influência do level-difference, distribuição ativa/inativa e diferenças protagonista/demônios conforme docs.
- Substituir vitória=>nível por XP acumulada; permitir multi-level, crescimento de stats, desbloqueio de skills e save.
- Preservar limitações úteis existentes, decidir explicitamente caps e recuperação.
**Testes:** XP antes/no/depois do limiar, vários níveis, cap, diferentes tipos de membro, unlocks e save/restore.
**Pronto quando:** nenhum caminho de vitória concede nível arbitrariamente; XP é persistente.

## Fase 4 — Fórmulas de ações
Implementar em pequenos incrementos: custo HP/SP; alvo único/todos/aleatório; precisão/evasão; dano físico/mágico/HP/proporcional; crítico e variância; hits; cura. Depois: passivas, counters, Focus e Pierce.
**Testes:** tabelas de cálculo, RNG controlado, recursos insuficientes, casos extremos e composição de modificadores.
**Pronto quando:** resultados testáveis e arredondamentos explícitos, sem dependência da renderização.

## Fase 5 — Afinidades e Press Turn
- Primeiro fechar a matriz de afinidades e prioridades; verificar interação com passivas.
- Auditar `PressTurnSystem` existente, comparar os outcomes `Normal/Pass/Bonus/Penalty/EndPhase` com regras documentadas e só mudar incompatibilidades provadas.
- Não trocar o sistema inteiro de turnos automaticamente.
**Testes:** tabela afinidade×categoria×passiva e transições completas de Press Turn, multi-target, erro/crit/weak/null/repel/drain.
**Pronto quando:** todas as transições e efeitos de turnos têm resultado especificado e testado.

## Fase 6 — Buffs, debuffs e estados
- Abranger stage/cap/multiplicador, duração, empilhamento, expiração, Dekaja/Dekunda, War Cry/Fog Breath/Taunt/Debilitate.
- Integrar estados confirmados: poison, panic, charm, bind, mute, sleep, shock, freeze etc.; validar recuperação, bloqueio de ação e afinidade.
- Rever itens existentes que alteram stats.
**Testes:** limites, refresh/stack, remoção, resistência, morte/troca/fim de luta e efeito em IA.
**Pronto quando:** nenhuma condição/modificação vaza entre batalhas indevidamente.

## Fase 7 — Catálogo de habilidades e animações
- Auditar campos reais: id/nome, tipo/elemento, potência, custo, alvo, hit/crit, hits, efeito/status, chance/unlock e animação.
- Preservar nomes/rotas que dão suporte aos personagens. Sem Magatama.
**Testes:** validar todas as skills e referências, aliases, unlock, animação e efeitos.
**Pronto quando:** entradas são executáveis ou exceções têm diagnóstico e teste.

## Fase 8 — Elenco SMT Nocturne e progressão
- Revisar fichas comuns, versões inimigas/chefes e múltiplas aparições; validar níveis/atributos/skills/afinidades.
- Confrontar números dos docs e marcar divergências.
**Testes:** auditoria do catálogo todo e cenários representativos de progressão/chefe.
**Pronto quando:** inconsistências são corrigidas ou justificadas em DECISIONS.

## Fase 9 — Crossovers
- Adaptar todos a XP, stats, afinidades, skills e regras compartilhadas; equivalentes Nocturne são referência possível, não conversão automática.
- Preservar identidade e animações, sem inflar artificialmente.
**Testes:** invariantes de catálogo, amostras por franquia, combate misto, save e simulação.
**Pronto quando:** todos usam o contrato comum e exceções têm motivo.

## Fase 10 — Encontros, campanha e bosses
- Usar nível do Demi-Fiend para seleção, não composição da equipe; considerar força de inimigo e grupo, progressão e requisito de chefe.
- Não proteger de resistências/weakness inconvenient e não ajustar ocultamente a favor do player.
- Definir tratamento de ausência de candidato sem encontro impossível e manter sequência de chefes.
**Testes:** limites de level, distribuição com seed, composição de grupo, bloqueios, chefes e campanha inicial/média/final.
**Pronto quando:** progressão é coerente, reproduzível e não softlocka.

## Fase 11 — Compêndio, morte/revive e persistência
- Somente desbloqueado/vivo/disponível pode ser invocado; derrota bloqueia até reviver.
- Migrar save; preservar XP, level, stats, skills e desbloqueios.
- Resolver via regra explícita recuperação após derrota; sem fusão.
**Testes:** transições, tentativas inválidas, saves antigos, round-trip, restart e recuperação de progressão.
**Pronto quando:** sem perda silenciosa ou bloqueio permanente.

## Fase 12 — IA inimigos comuns
- Aplicar NON existente sem preencher lacunas por engenharia reversa nova; condições, prioridade, peso, rejeição, target e fallback.
- Incorporar recurso, skill, status, afinidade e comportamento particular; não tornar todos perfeitamente inteligentes.
**Testes:** RNG fixo, prioridade, ponderação, skill inválida, falta de SP, status e fallback.
**Pronto quando:** comportamento rastreável e determinístico nos fixtures.

## Fase 13 — IA chefes
- Aplicar dados existentes de abertura, fase, HP, reação, summon e seleção de alvo.
- Usar matriz AISCR já reportada; lacunas viram aproximação documentada.
**Testes:** por chefe/fase/condição, sequência, escolha de alvo e fallback.
**Pronto quando:** cobertura declarada não excede cenários realmente exercitados.

## Fase 14 — Balanceamento/simulação
- Definir metas de taxa de vitória, duração, consumo de recursos e ritmo de unlock após baseline.
- Rodar campanhas/simulações com seeds fixas; ajustar dados do DSP e registrar cada decisão.
**Testes:** campanhas inteiras, variedade de seeds, extremos e crossover.
**Pronto quando:** campanha zerável, sem softlock ou encontros desproporcionais por seleção; trade-offs registrados.

## Fase 15 — Aceitação multiplataforma
- Suite completa Linux e Windows quando disponível; regressões, instalação/saves, performance e verificações manuais do usuário.
**Pronto quando:** requisitos classificados como passou/parcial/adiado; nenhuma falha inexplicada e plataforma não testada declarada.

## Portões
Cada fase exige documentação, testes específicos, regressões relevantes, log local analisado e update de PROGRESS. Mudança de teste só quando comportamento anterior foi deliberadamente substituído e motivo foi anotado. IA não alega compilação/teste local sem evidência do comando.
