# Reconstrução de batalha e progressão DSP

Documentação persistente para aprimorar o sistema existente do DSP em direção a SMT III: Nocturne, preservar crossovers compatíveis e manter as diferenças entre fatos de código, dados de guia, observações comunitárias e decisões DSP.

## Estado atual

- Branch: `shared-desktop-renderer`; HEAD confirmado nesta continuação: `5eb1a829aa662ea8d5f51a304a1238e78eff7ce8`. Alterações locais preexistentes continuam preservadas; a auditoria e correção de nível de chefes da Fase L estão em andamento.
- Fases corretivas A, B e C concluídas em Linux. C passou build integral e CTest 77/77 em 2.568,72 s; `roster-rendering` confirmou 250/250 fichas elegíveis.
- Fase D concluída no Linux: inventário individual de 55 perfis sem `nocturneSource`, com 49 perfis crossover em etapas DSP, cinco chefes em gate próprio e Alice sem classificação por proveniência incerta. CTest passou 78/78 e o roster 250/250; veja a validação e a falha ambiental inicial em `PROGRESS.md`.
- Fase E concluída em Linux: limiares de XP ENC, curva aproximada por nível-base, crescimento de atributos e Watchful de reserva. Build e CTest 78/78 aprovados; roster 250/250. O valor 311/98 foi um marco histórico intermediário da Fase F, não o inventário atual.
- Fases corretivas F–K estão concluídas no escopo sustentado pelas referências locais e testes disponíveis. I é aproximação DSP, sem equivalência NON; J tem validação de metadados/tamanho nominal, enquanto a comparação de altura renderizada ainda depende de GL; K tem regressões do raio/flash registradas. Fase L segue aberta. `BOSS_PROGRESSION.md` discrimina 60 formações/76 posições/67 IDs no runtime, mais o sighting separado de Herobrine (61 definições/77 posições/68 IDs). Checkpoint versão 2 está em validação: o save legado é respaldado byte a byte, não misturado, e a campanha inicia limpa com Demi-Fiend JSON e Pixie. XP pertence só a instâncias do jogador; inimigos usam nível JSON e vitais fixos de aparição. Campanha integral até Kagutsuchi e portão CTest continuam pendentes. Windows não testado.
- A campanha por etapa regional e os checkpoints persistem `campaignStage`; a lista de testes e limitações observadas está em `PROGRESS.md` e `TEST_PLAN.md`.
- Windows nativo não foi testado. Alterações locais não relacionadas, incluindo Demi-Fiend e referências, permanecem no working tree.

## Índice

- [ROADMAP](ROADMAP.md) — fases e critérios de aceitação.
- [PROGRESS](PROGRESS.md) — estado e evidência real de execução.
- [MECHANICS](MECHANICS.md) — regras, aproximações e limites.
- [SOURCES](SOURCES.md) — referências e rastreabilidade.
- [DECISIONS](DECISIONS.md) — decisões específicas do DSP.
- [TEST_PLAN](TEST_PLAN.md) — casos e portões de validação.
- [CAMPAIGN_ENCOUNTER_MATRIX](CAMPAIGN_ENCOUNTER_MATRIX.md) — etapas lógicas derivadas das regiões A05.
- [BOSS_PROGRESSION](BOSS_PROGRESSION.md) — evidência de nível e contexto documental por aparição cadastrada.
- [CORRECTIVE_TRACEABILITY](CORRECTIVE_TRACEABILITY.md) — matriz de requisitos corretivos.
- [CROSSOVER_PROFILE_AUDIT](CROSSOVER_PROFILE_AUDIT.md) — inventário de crossover que iniciou D.
- [PASSIVE_SKILL_AUDIT](PASSIVE_SKILL_AUDIT.md) — inventário atual das flags pendentes por subsistema.
- [CHANGELOG](CHANGELOG.md) — commits e etapas entregues.
- [nocturne_reverse_engineering_dsp.md](references/nocturne_reverse_engineering_dsp.md) — achados existentes de NON/AISCR e seus limites.

## Estado da trilha corretiva

- Fases H–K concluídas no escopo verificável, com lacunas AISCR e de display documentadas. A correção de 30 HP/12 MP concluiu a revisão E e precede a simulação L.
- Fase K teve 80/80 casos distintos fora do roster aprovados em perfis gráficos compatíveis; nenhum perfil único aprovou todos simultaneamente. A revisão E de stats passou build e quatro testes focais; as partições amplas estão registradas em `PROGRESS.md`. Fase L está começando.

## Regras para continuar

1. Ler o estado persistente e somente as fontes/código relevantes para a fase ativa.
2. Tratar o checkout e os resultados executados como autoridade sobre o estado real.
3. Distinguir informação de guia, observação comunitária, aproximação e decisão DSP.
4. Não iniciar engenharia reversa nova nem depender de pesquisa externa.
5. Registrar comandos e resultados observados; não transformar resultados históricos em validação da mudança atual.
6. Preservar testes existentes e alterações locais do usuário; nunca contornar uma falha alterando expectativas sem autorização.
