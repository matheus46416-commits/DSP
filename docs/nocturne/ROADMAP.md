# Roadmap de combate

O roadmap é sequencial. Cada fase deve terminar com documentação atualizada, testes direcionados e regressões existentes aprovadas antes de iniciar a seguinte. Os valores concretos ficam pendentes até a fase de especificação baseada nas fontes disponíveis e no código atual.

## Fase 0 — Inventário e planejamento
- Registrar branch, commit, estrutura e subsistemas atuais.
- Catalogar fontes, restrições de redistribuição e incertezas.
- Definir critérios para cada fase.
- **Saída:** documentação inicial desta pasta.
- **Estado:** documentação inicial preparada; validar no checkout local do usuário.

## Fase 1 — Auditoria do combate existente
- Mapear loop de batalha, ações, alvos, fórmulas, turnos, estado e salvamento.
- Localizar código e testes existentes antes de propor refatorações.
- Distinguir comportamento já implementado, divergências conhecidas e lacunas.
- **Saída:** mapa de código, baseline de testes e lista priorizada de lacunas.

## Fase 2 — Modelo de dados e regras de progressão
- Definir curva de XP, recompensas da batalha e requisitos de level.
- Especificar progressão do Demi-Fiend, demônios ativos/inativos e aprendizado de habilidades.
- Resolver arredondamento, limites, empate e persistência.
- **Saída:** especificação com exemplos numéricos e testes unitários de referência.

## Fase 3 — Resolução de ações e afinidades
- Formalizar categorias de habilidade, custo, alvos, acerto, dano, crítico e afinidades.
- Definir interação com fraqueza, resistência, anulação, reflexão e absorção conforme evidência.
- Implementar em pequenos componentes determinísticos.
- **Saída:** testes unitários para cada classe de ataque e afinidade.

## Fase 4 — Press Turn e economia de ações
- Especificar ganhos/perdas de ações, acertos em fraqueza/crítico, falhas, bloqueios e ações sem efeito.
- Cobrir sequência de turno, limites e casos compostos.
- **Saída:** testes de tabela e cenários de combate reproduzíveis.

## Fase 5 — Buffs, debuffs e estados
- Definir estágios, limites, duração, remoção e efeitos derivados.
- Cobrir acumulação, expiração, morte, troca de combate e habilidades de limpeza.
- **Saída:** testes para transições e interação com ações/afinidades.

## Fase 6 — IA NON e fallback
- Integrar seleção por tabelas, condições, pesos e alvos com interface pura de decisão.
- Documentar fallback DSP onde os dados não determinam comportamento.
- **Saída:** testes determinísticos com RNG controlado.

## Fase 7 — IA AISCR incremental
- Implementar somente procedimentos com cobertura definida, começando pelos casos e chefes priorizados.
- Manter rastreabilidade por procedimento e não alegar cobertura completa.
- **Saída:** matriz procedimento × cenário, testes diferenciais/sintéticos e fallback explícito.

## Fase 8 — Encontros e adequação de nível
- Modelar seleção de demônios/inimigos usando nível do Demi-Fiend e dados de encontros disponíveis.
- Resolver grupos, pesos, variação e proteção contra encontros impraticáveis como decisões explícitas do DSP.
- **Saída:** testes de distribuição com semente fixa e validação de bandas de nível.

## Fase 9 — Integração, balanceamento e persistência
- Integrar mecânicas sem acoplamento indevido com renderização.
- Validar migração/compatibilidade de saves e conteúdo externo.
- Balancear através de simulações e cenários de referência.
- **Saída:** relatório de métricas, regressões e decisões de balanceamento.

## Fase 10 — Validação de aceitação
- Executar suíte completa nas plataformas disponíveis e testes manuais necessários.
- Resolver falhas, documentar limitações e marcar cada requisito como atendido/parcial/adiado.
- **Saída:** PROGRESS final, resultados anexados e lista de pendências.

## Portões de qualidade
Cada fase precisa de: especificação revisada, testes novos, regressões, comportamento determinístico quando possível, nenhuma quebra silenciosa de save e atualização de PROGRESS/SOURCES/DECISIONS. Não iniciar a fase seguinte com falha não explicada.
