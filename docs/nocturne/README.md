# Reconstrução de batalha e progressão DSP

Documentação persistente para aprimorar o sistema existente do DSP em direção a SMT III: Nocturne, preservar crossovers compatíveis e manter as diferenças entre fatos de código, dados de guia, observações comunitárias e decisões DSP.

## Estado atual

- Branch: `shared-desktop-renderer`; HEAD confirmado em 2026-12-23/24: `0729a481eae8607cc8ef77af72f7e769f75be160`. Há muitas alterações locais preexistentes, incluindo `catalog/characters/DemiFiend.json` e referências; preservá-las e não incluí-las em staging por conveniência.
- Fases corretivas A, B e C concluídas em Linux. C passou build integral e CTest 77/77 em 2.568,72 s; `roster-rendering` confirmou 250/250 fichas elegíveis.
- Fase D concluída no Linux: inventário individual de 55 perfis sem `nocturneSource`, com 49 perfis crossover em etapas DSP, cinco chefes em gate próprio e Alice sem classificação por proveniência incerta. CTest passou 78/78 e o roster 250/250; veja a validação e a falha ambiental inicial em `PROGRESS.md`.
- Fase E concluída em Linux: limiares de XP ENC, curva aproximada por nível-base, crescimento de atributos e Watchful de reserva. Build e CTest 78/78 aprovados; roster 250/250. O valor 311/98 foi um marco histórico intermediário da Fase F, não o inventário atual.
- Fases corretivas F, G e H estão concluídas no escopo sustentado pelas referências locais. No portão mais recente, build completo já estava atualizado e CTest passou 78/78 selecionados em 871,38 s; a única omissão foi `roster-rendering`, a pedido explícito. A Fase I foi iniciada com cobertura de ator inimigo comum na policy AI existente; o teste focal passou 1/1 em 17,34 s. NON executável e suas tabelas completas continuam indisponíveis; não se alega equivalência original. Windows não testado.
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

- Fase H concluída no escopo documentado e testado; lacunas concretas e AISCR incompleto permanecem registrados.
- Fase I continua em andamento; os testes focalizados da IA passaram, mas o CTest amplo está bloqueado pela indisponibilidade do X server. Trabalho independente da Fase J começou: a sincronização visual consulta `battleForm()` e o mosquito recebeu altura-alvo configurada menor que a de Pixie; captura/renderização comparativa ainda não foi validada.
- O portão H foi 78/79 (78 aprovados; `roster-rendering` omitido a pedido). Após a mudança de I, CTest amplo tentou 78 e teve 42 aprovados/36 abortos por X inacessível. Xvfb não consegue abrir sockets neste host; offscreen também não oferece contexto OpenGL. A nova regressão I passou isolada. O trabalho independente J iniciou e aguarda validação visual.

## Regras para continuar

1. Ler o estado persistente e somente as fontes/código relevantes para a fase ativa.
2. Tratar o checkout e os resultados executados como autoridade sobre o estado real.
3. Distinguir informação de guia, observação comunitária, aproximação e decisão DSP.
4. Não iniciar engenharia reversa nova nem depender de pesquisa externa.
5. Registrar comandos e resultados observados; não transformar resultados históricos em validação da mudança atual.
6. Preservar testes existentes e alterações locais do usuário; nunca contornar uma falha alterando expectativas sem autorização.
