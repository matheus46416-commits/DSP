# Reconstrução de batalha e progressão DSP

Esta pasta documenta a evolução incremental do sistema já existente do DSP para uma aproximação testável de SMT III: Nocturne, preservando crossover e comportamento próprio.

## Estado
- Branch: `shared-desktop-renderer`.
- HEAD auditado: `6031cbeb66ec1986d482acbb8990dd94a502415e`.
- Fase 0: inventário estático registrado; baseline de execução local ainda pendente.
- Nenhuma mecânica alterada.

## Índice
- [ROADMAP](ROADMAP.md) — fases dependentes e portões de conclusão.
- [PROGRESS](PROGRESS.md) — estado, mapa confirmado, evidência e próxima tarefa.
- [MECHANICS](MECHANICS.md) — contratos das regras a fechar.
- [SOURCES](SOURCES.md) — fontes e rastreabilidade.
- [DECISIONS](DECISIONS.md) — decisões e aproximações.
- [TEST_PLAN](TEST_PLAN.md) — cobertura e critérios objetivos.
- [references/nocturne_reverse_engineering_dsp.md](references/nocturne_reverse_engineering_dsp.md) — relatório prévio de engenharia reversa relevante principalmente à IA.

## Regras para continuar
1. Ler este arquivo, ROADMAP, PROGRESS e DECISIONS.
2. Abrir só fontes e arquivos de código necessários para a fase ativa.
3. Usar o código como verdade para o estado atual e fontes fornecidas para orientar regras pretendidas.
4. Marcar cada item como fato do código, informação de guia, observação comunitária, aproximação ou decisão DSP.
5. Não continuar engenharia reversa nem depender de pesquisa externa.
6. O usuário compila/executa localmente e envia logs; não afirmar validação sem evidência.
7. Não alterar expectativas de teste só para obter passe.
