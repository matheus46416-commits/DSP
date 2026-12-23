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


## Fase 11 — compêndio, revive e saves (concluída em Linux)

- Saves incluem personagens derrotados; novas invocações são bloqueadas para espécies que só possuem instâncias derrotadas. Adicionado `revive ID`, que preserva identidade, level, XP e recursos.
- Revive em combate e por interação mantém a transição visual existente e copia a progressão do snapshot; o comando direto de revive mantém a ID persistida.
- Adicionado teste independente para disponibilidade, derrotas, saves, limites e progressão. Build passou; CTest integral 71/71 em 2.460,34 s, roster 266/266 em 1.772,44 s.


## Fase 12 — início da IA comum

- Adicionado teste independente da seleção ponderada seedable: boundaries, pesos inválidos, duplicatas, 120.000 amostras `1:3:0`, RNG de batalha reproduzível, falta de MP e tactic attack. Build do alvo e teste isolado passaram 1/1. A policy DSP segue sem equivalência NON porque os catálogos executáveis estão ausentes.

## Fase 12 — IA comum (concluída como aproximação DSP)
- Seleção score-weighted coberta por teste de proporções seedable e integração em combate, recursos e tática. NON original segue sem tabelas/catálogos executáveis.
- Linux: build completo passou; CTest integral 72/72 (0 falhas/skips/omissões), 2.413,65 s; roster 266/266 em 1.708,20 s; filtro ausente.
- Fase 13 iniciada com auditoria das referências AISCR; sequências completas e módulo independente não estão disponíveis neste checkout.

## Fase 13 — fallback DSP de IA de chefes
- Teste independente dos quatro chefes citados no resumo AISCR: ação desbloqueada, custo MP e alvo válido via IA comum. Fichas atuais só declaram `physical`; nenhum script original foi inferido.
- Teste direcionado passou 1/1 em 17,48 s; a integral final Linux passou 74/74 (2.482,64 s), com roster 266/266. AISCR por fase continua sem material executável; Fase 14 de simulação/balanceamento iniciada.

## Fase 14 — balanceamento seedado no escopo disponível
- Teste novo cobre 32 duelos simétricos com iniciativa alternada (16 vitórias por lado; média 25 ações) e oito microcampanhas de quatro encontros (8/8 completas; média 3 ações/encontro). Nenhum dado de produção foi ajustado sem evidência.
- Linux integral após os alvos F13/F14: build passou; CTest 74/74, 2.482,64 s; roster 266/266 em 1.742,07 s. Windows/manual pendentes.
- Fase 15 iniciada com a aceitação Linux concluída e pendências multiplataforma registradas.


## Fase 15 — aceitação Linux registrada
- Build Linux e CTest integral passaram: 74/74, zero falhas/skips/omissões, 2.482,64 s; `roster-rendering` passou 266/266 e o filtro estava ausente.
- Windows nativo não foi validado: ambiente sem toolchain MinGW/Windows. Wine disponível não é evidência de teste nativo. A fase e o roadmap permanecem abertos para essa validação e inspeção manual.
- F14 publicada em `042c0f4f20ca55d5b06dae2939436f4e0c73b12a`; este registro é documental e não altera código/testes.


## Correção: protagonista e checkpoint (2026-12-23)
- Nova campanha passa a iniciar apenas com Demi-Fiend. Summons de elenco exigem checkpoint e nível compatível; chefes usam unlocks. Pool de encontros não inclui Demi-Fiend.
- Demi-Fiend fica sempre no Time A, não pode ser duplicado/exorcizado/revivido isoladamente, e sua derrota retorna roster/XP/progresso de chefes ao snapshot persistido do último chefe vencido.
- Novo cenário desktop valida bloqueio de Dionysus nível 44, lado de batalha e rollback. Build direcionado passou; dois testes direcionados passaram. Suíte integral ainda pendente.

## Validação e integração de protagonista/checkpoint (2026-12-23)
- Corrigido gate de summons para funcionar no runtime de campanha e manter catálogos sem protagonista/fixtures de harness isolados; exceções de benchmark são explícitas e não alteram produção.
- Sob autorização do usuário, fixtures conflitantes agora modelam checkpoint e nível de Michael corretamente; cenários sintéticos de fade/Herobrine identificam seus modos controlados.
- Build Linux completo passou; CTest integral passou 75/75 em 2.571,97 s; roster 266/266 em 1.762,62 s; sem skips ou filtros. Windows não testado.

## Corrige posição do Demi-Fiend após checkpoint (2026-12-23)
- Ao restaurar checkpoint, posições são limitadas ao desktop atual e o cache de posição nativa do overlay é invalidado antes de reaplicar a coordenada restaurada.
- A regressão simula overlay stale no canto, derrota, restore e arrasto subsequente; modelo e janela permanecem sincronizados.
- Build Linux passou; CTest integral passou 75/75 em 2.599,51 s; `roster-rendering` 266/266 em 1.791,57 s. Windows não testado.
