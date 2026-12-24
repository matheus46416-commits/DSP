# Reconstrução de batalha e progressão DSP

Documentação persistente para aprimorar o sistema existente do DSP em direção a SMT III: Nocturne, preservar crossovers compatíveis e manter as diferenças entre fatos de código, dados de guia, observações comunitárias e decisões DSP.

## Estado atual

- Branch: `shared-desktop-renderer`; HEAD confirmado no começo desta continuação: `be4d2877bba9374f440b8f24d3578f07a62c2e27`. A correção de atributos do Demi-Fiend está no working tree junto de alterações locais preexistentes, que permanecem preservadas.
- Fases corretivas A, B e C concluídas em Linux. C passou build integral e CTest 77/77 em 2.568,72 s; `roster-rendering` confirmou 250/250 fichas elegíveis.
- Fase D concluída no Linux: inventário individual de 55 perfis sem `nocturneSource`, com 49 perfis crossover em etapas DSP, cinco chefes em gate próprio e Alice sem classificação por proveniência incerta. CTest passou 78/78 e o roster 250/250; veja a validação e a falha ambiental inicial em `PROGRESS.md`.
- Fase E concluída em Linux: limiares de XP ENC, curva aproximada por nível-base, crescimento de atributos e Watchful de reserva. Build e CTest 78/78 aprovados; roster 250/250. O valor 311/98 foi um marco histórico intermediário da Fase F, não o inventário atual.
- Fases corretivas F–K estão concluídas no escopo sustentado pelas referências locais e testes disponíveis. I é aproximação DSP, sem equivalência NON; J confirma visualmente a forma auxiliar sem trocar identidade; K recupera o contato do raio e flash localizado. A revisão E dos atributos do Demi-Fiend foi implementada e seus quatro testes direcionados passaram. Na validação ampla, 79/80 passaram sem compositor; `native-item-vision` passou ao repetir com compositor. Os 80 testes distintos fora do roster têm aprovação observada nos perfis compatíveis, mas não houve uma execução única 80/80; `roster-rendering` foi omitido por pedido do usuário. Fase L é a próxima. Windows não testado.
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
