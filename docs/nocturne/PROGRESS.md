# Progresso

## Estado
- Última fase concluída: Fase 0 — inventário e baseline.
- Fase atual: Fase 1 — especificação de dados/regras e contratos; nenhuma mecânica alterada ainda.
- Branch: `shared-desktop-renderer`
- Commit-base desta auditoria: `6031cbeb66ec1986d482acbb8990dd94a502415e`
- Fase atual: 0 — inventário/roadmap; análise estática concluída e baseline recebido.
- Código de mecânicas alterado nesta iniciativa: não.
- Baseline Linux recebido do usuário: 64/65 passaram (98%); falhou o teste 21 `summon-anatomy-regression` (desktop/presentation), duração total reportada 2082,08 s. A saída não trouxe a mensagem interna de falha.
- CI de GitHub Actions para este commit: nenhuma execução/status retornada pela API consultada; isso não significa que tenha passado.

## Inventário confirmado
- `src/Core.h`: `Stats` tem HP/MP, ataque/defesa/velocidade, level/magic/luck; `DemonInstance` declara level progressão via `gainLevel`, stats efetivos e serialização. Contém `PressTurnSystem`, `CombatChoice`, `CombatImpact`, `CombatAI` e `TeamBattleController`. O controlador possui estados, estágios, barreiras, Focus, custos, afinidades e RNG injetável.
- `src/Core.cpp`: implementação de catálogo, instâncias, afinidades/progressão e controlador (arquivo grande; deve ser navegado por símbolos durante fases futuras).
- `src/ServiceCombat.cpp`: montagem de chefes, `startBattle`, regras de elegibilidade/desbloqueio e integração com arena.
- `src/ServiceSimulation.cpp`: tick, avanço de batalha, apresentação e agendamento de encontros.
- `src/ServiceBattlePresentation.cpp`: relatórios, level-up pendente e aviso de skill.
- `src/ServicePersistence.cpp`: salvamento/restauração.
- `catalog/demons.json`: JSON extenso; marca `DSP-Nocturne-Progression-Full-1.0`, contém níveis, afinidades e `skillDetails`. O nome de versão não prova fidelidade da fórmula.
- `vfx/attacks/index.json`, `routes.json`, `src/NocturneInteractions.h`: roteamento/interações de ataques e VFX; não são o motor matemático.
- `tests/core_tests.cpp`: controlador, estados e progressão por ganho direto.
- `tests/progression_tests.cpp`: cada espécie, `gainLevel`, limites, unlocks e round-trip; sem casos de XP acumulada vistos.
- `tests/persistence_restore_tests.cpp`: save/restore, filtro de entradas e falha atômica.
- `tests/simulation_policy_tests.cpp`, `simulation_coordination_tests.cpp`: políticas e coordenação do tick.
- `tests/nocturne_routes.cpp`: cobertura de rotas de skills/VFX, não de IA NON/AISCR.
- `tests/encounter.cpp`: teste existente de encontro; revisar antes de especificar o sistema novo.
- CMake usa C++20, Qt6, assimp e glm; define `dsp-core` e registra alvos CTest.

## Evidência de baseline disponível
O usuário reportou anteriormente que um subconjunto de seis testes passou após correção de renderer. Isso não é baseline integral da iniciativa de batalha. A última suíte integral compartilhada antes desse subconjunto indicava falhas 52/53; não atribuir esse resultado ao HEAD atual sem rerun. Nenhuma workflow run foi retornada para o commit acima.

## Critério pendente para fechar F0
Executar no checkout Linux atualizado:
```sh
git status --short --branch
git rev-parse HEAD
cmake --build build-linux -j"$(nproc)"
ctest --test-dir build-linux --output-on-failure
```
Registrar a saída sem editar expectativas para esconder falhas. Para Windows, registrar separadamente quando disponível. A Fase 1 deve preservar o risco visual conhecido. Se voltar a falhar, capturar a saída detalhada de `dsp-rendering-smoke-tests --summon-anatomy` e repetir controladamente para distinguir intermitência de regressão.
