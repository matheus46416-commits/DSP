# Reconstrução de batalha e progressão DSP

Esta pasta documenta a evolução incremental do sistema já existente do DSP para uma aproximação testável de SMT III: Nocturne, preservando crossover e comportamento próprio.

## Estado
- Branch: `shared-desktop-renderer`.
- HEAD confirmado em 2026-12-22: `35136ceea9ad14fd3512098de1e547ea382a75eb` (registro de aceitação Linux F15 publicado).
- Fase 0: inventário documentado; resultados de display indisponível são históricos. Na validação Linux final desta retomada, CTest integral passou 65/65, incluindo `roster-rendering` em 1.748,29 s; tempo total 2.404,16 s. O log reporta 266/266 fichas renderizadas.
- A reconstrução está em progresso. Fases 1–10 estão concluídas no Linux dentro das regras e aproximações registradas; Fase 10 separa aliados/inimigos, limita quantidade e soma de níveis por política DSP baseada no level do Demi-Fiend. Validação integral Linux após a implementação final: 70/70 testes, roster 266/266 em 2.158,45 s, 2.869,85 s total. Fase 11 concluída em Linux: derrota persistida, espécies dead-only bloqueadas, revive e XP preservados; CTest integral passou 71/71 e roster 266/266. Fase 12 concluída como aproximação DSP: IA comum pontua candidatos e os amostra com RNG injetado; CTest integral passou 72/72 (2.413,65 s), roster 266/266 (1.708,20 s). Fase 13 concluída como fallback DSP testado: as quatro fichas locais dos chefes mencionados usam apenas `physical`; teste garante ação legal pela IA comum, sem alegar script AISCR. Fase 14 concluída no escopo de simulações DSP disponíveis: 32 combates simétricos fixos (16 vitórias por lado com iniciativa alternada) e microcampanha de 8 seeds/4 encontros, 8/8 concluída. Fase 15: aceitação Linux aprovada com 74/74 testes e roster 266/266; validação nativa Windows está bloqueada neste ambiente sem toolchain Windows, e inspeção manual permanece pendente. O marcador das passivas counter continua não implementado por decisão rastreada. Windows não foi testado.

## Índice
- [ROADMAP](ROADMAP.md) — fases dependentes e portões de conclusão.
- [PROGRESS](PROGRESS.md) — estado, mapa confirmado, evidência e próxima tarefa.
- [MECHANICS](MECHANICS.md) — contratos das regras a fechar.
- [SOURCES](SOURCES.md) — fontes e rastreabilidade.
- [DECISIONS](DECISIONS.md) — decisões e aproximações.
- [TEST_PLAN](TEST_PLAN.md) — cobertura e critérios objetivos.
- [references/nocturne_reverse_engineering_dsp.md](references/nocturne_reverse_engineering_dsp.md) — resumo de achados NON/AISCR e seus limites; não inclui os dados executáveis/tabelas completos.

## Regras para continuar
1. Ler este arquivo, ROADMAP, PROGRESS e DECISIONS.
2. Abrir só fontes e arquivos de código necessários para a fase ativa.
3. Usar o código como verdade para o estado atual e fontes fornecidas para orientar regras pretendidas.
4. Marcar cada item como fato do código, informação de guia, observação comunitária, aproximação ou decisão DSP.
5. Não continuar engenharia reversa nem depender de pesquisa externa.
6. Registrar comandos e resultados efetivamente observados; baseline informado pelo usuário permanece evidência histórica, separado da execução neste ambiente.
7. Não alterar expectativas de teste só para obter passe.

## Correção de campanha validada (2026-12-23)
- Demi-Fiend inicia a campanha sozinho, permanece no Time A, nunca aparece no Time B, e a morte restaura o último checkpoint de chefe.
- Após checkpoint, summons comuns respeitam o nível-base do protagonista; chefes continuam sob `bossUnlocks`. Esta regra é uma aproximação DSP documentada em D-033.
- Build Linux completo passou; CTest integral passou 75/75 em 2.571,97 s; o roster ativo passou 266/266 em 1.762,62 s. Windows não testado; artefatos locais não relacionados permanecem no working tree.
