# Changelog da reconstrução

## Fase 8 — elenco Nocturne e aparições de chefes

- Diferenciadas as vitals das duas aparições documentadas de Thor e Dante, aplicadas pelo ordinal persistido de vitórias. Os perfis comuns continuam a fornecer nível, afinidades e skills.
- Adicionada policy pura e teste CTest dedicado para os perfis, fallback e índices inválidos.
- Fontes locais: `references/demon-encounter-list.md` para HP/MP por aparição; `references/bestiary.md` para o cruzamento de Pixie e o nível não informado de Matador.
- Validação Linux: build completo aprovado; CTest integral 68/68, sem skips, 2.412,65 s; roster 266/266, 1.758,20 s. Windows não testado.


## Fase 9 — contrato dos crossovers

- Adicionado teste independente que valida o schema compartilhado das 69 fichas sem `nocturneSource`, executa uma batalha mista Mario/Steve contra Pixie/Imp e confere identidade/HP após round-trip do save.
- Mantidos os níveis, kits e regras comuns atuais; sem fontes crossover locais que justifiquem reescala ou bônus de franquia.
- Validação Linux: build completo aprovado; CTest integral passou 69/69 sem falhas, skips ou omissões em 2.499,71 s. `roster-rendering` aprovou 266/266 em 1.825,82 s. Windows não testado.


## Fase 10 — encontros por nível e força coletiva

- O serviço agora mantém o grupo ativo (até quatro combatentes) na equipe aliada e cria adversários separadamente. A quantidade de oponentes depende do level do Demi-Fiend (teto crescente de 1 a 4 por faixas) e slots globais; não lê composição ou afinidades da equipe.
- A policy amostrada por RNG bounded respeita candidatos -8/+3, limite coletivo de soma de níveis `DF level × count` e fallback mais próximo para catálogos esparsos. Inimigos de boss continuam fora do pool até o desbloqueio, e a sequência de bosses permanece. Thresholds/budget são decisões DSP, sem odds originais confirmadas.
- Validação Linux: build completo passou; CTest integral passou 70/70 sem skips/omissões/falhas em 2.869,85 s. `roster-rendering` aprovou 266/266 em 2.158,45 s. Windows não testado.


## Fase 11 — compêndio, revive e saves (em validação)

- Saves incluem personagens derrotados; novas invocações são bloqueadas para espécies que só possuem instâncias derrotadas. Adicionado `revive ID`, que preserva identidade, level, XP e recursos.
- Revive em combate e por interação mantém a transição visual existente e copia a progressão do snapshot; o comando direto de revive mantém a ID persistida.
- Adicionado teste independente para disponibilidade, derrotas, saves, limites e progressão. Build integral e teste novo foram executados; CTest integral desta fase ainda pendente.
