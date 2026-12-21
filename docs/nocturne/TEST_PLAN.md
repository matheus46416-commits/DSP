# Plano de testes por fase

## Regras
Toda regra aleatória deve aceitar RNG controlável ou seed reproduzível. Testar limites, inválidos e interações. Não enfraquecer expectativas para obter aprovação; mudança deliberada de regra exige atualizar justificativa e teste. Testes do usuário registram comando, plataforma, configuração, quantidade e falhas. A apresentação visual não substitui validação da regra.

| Fase | Testes a criar/estender | Critério |
|---|---|---|
| F0 baseline | CTest completo e repetição direcionada de falhas | saída e ambiente registrados; nada declarado sem log |
| F1 dados/schema | parse de catálogo/skills/afinidades, campos inválidos e compatibilidade save | catálogo íntegro e migração round-trip |
| F2 fluxo | start/turn/target/end/cancel/report e RNG controlado | invariantes preservados sem dependência visual |
| F3 XP | limiar -1/igual/+1, multi-level, diferença de nível, distribuição, inativos, unlock, caps/save | sem level automático por vitória; persistência exata |
| F4 cálculos | dano, cura, custo, hit/evasion/crit, variance, hit count e targets | tabelas de caso determinísticas e bounds |
| F5 afinidades | matriz ataque×afinidade×passiva; refletir/absorver multi-target | todos os outcomes definidos e cobertos |
| F6 statuses/buffs | max/min stage, stack, duração, limpa, imunidade, morte/troca e itens | estados e modificadores sem vazamento entre batalhas |
| F7 skill catalog | campos e efeitos, unlock, custo, target e rota de animação | IDs existentes e dados válidos |
| F8–9 elenco | validador de todos os JSON; aliados vs inimigos/chefes; crossover | exceções explícitas e nenhum perfil inválido |
| F10 encounters | banda/nível, potência de grupo, weights, seed, limite e fallback | distribuição reprodutível e sem tuning oculto por party |
| F11 compendium/save | unlocked/living/available, defeat/revive, upgrade e migração | sem perda de progresso/softlock |
| F12 IA comum | NON conditions/ordered pair/weights/rejection/target/fallback | decisões determinísticas com RNG fake |
| F13 chefe IA | aberturas/fases/thresholds/alvos/skills especiais/subordinados | cenários cobrem somente o comportamento documentado |
| F14 balance | simulações repetíveis de combate e campanha, métricas de recursos e bloqueios | metas definidas após baseline e resultados persistidos |
| F15 aceitação | suite integral Linux/Windows disponível, smoke/manual/performance | toda falha explicada; plataforma ausente marcada pendente |

## Baseline
Nenhuma saída integral de CTest foi registrada para esta iniciativa. Rodar no checkout atualizado:
```sh
cmake --build build-linux -j"$(nproc)"
ctest --test-dir build-linux --output-on-failure
```
Em Windows, usar o preset/comando existente no repositório e registrar a saída. Não inferir compatibilidade Windows de um teste Linux.
