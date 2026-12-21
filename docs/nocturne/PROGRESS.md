# Progresso

## Estado da reconstrução
- Branch: `shared-desktop-renderer`.
- HEAD consultado: `86b73a29a0e0be15b1837d14be42423c099a82c3`.
- Fase atual: Fase 0 — auditoria e baseline.
- Mecânicas alteradas nesta iniciativa: nenhuma.
- Build/testes locais desta fase: não executados; resultado depende da validação local do usuário.

## Inspeção estática confirmada
- `src/Core.h`: `Stats` contém HP, MP, attack, defense, speed, level, magic e luck; declara progressão/desbloqueio por nível, afinidades e `BattleReport`.
- `src/Core.cpp`: implementação do catálogo/instância e serialização central.
- `src/ServiceCombat.cpp`: sequência de chefes e início/orquestração de batalha.
- `src/ServiceSimulation.cpp`: tick, avanço de batalha, apresentação e agendamento.
- `src/ServiceBattlePresentation.cpp`: apresentação de resultado, level-up e skills aprendidas.
- `src/ServicePersistence.cpp`: save/restore e filtro de instâncias.
- `catalog/demons.json`: catálogo JSON extenso com level, afinidades e `skillDetails`; versão declarada `DSP-Nocturne-Progression-Full-1.0`.
- `tests/progression_tests.cpp`: percorre catálogo, testa `gainLevel`, limite, serialização e unlock. Não cobre XP acumulada.
- `tests/core_tests.cpp`: cobre controlador de batalha, condições, status e progressão direta por level.
- `tests/persistence_restore_tests.cpp`: save/restore, filtro e atomicidade de restore.
- `tests/simulation_policy_tests.cpp` e `tests/simulation_coordination_tests.cpp`: políticas e coordenação de simulação.
- `tests/nocturne_routes.cpp`: coerência entre habilidades e rotas VFX; não é teste de IA NON/AISCR.
- `src/NocturneInteractions.h`, `vfx/attacks/index.json`, `routes.json`: interações/rotas de efeitos; não demonstram sozinhas um motor matemático completo.

## Lacunas confirmadas ou a confirmar
1. Testes observados exercitam ganho de nível direto; não encontrei cobertura de XP acumulada nos arquivos verificados.
2. É necessário auditar `TeamBattleController` e `ServiceCombat.cpp` por inteiro para registrar fórmulas, turn economy, afinidade e alvos com precisão.
3. Existência de campos no JSON não prova que cada campo seja aplicado no runtime.
4. Baseline completo de CTest ainda não foi fornecido/executado nesta fase.

## Próximo passo
Completar o mapeamento de símbolos e fluxo de regra no controlador de batalha, capturar o baseline local completo e atualizar este registro com resultados reais antes da primeira alteração de mecânica.
