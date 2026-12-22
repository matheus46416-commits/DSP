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
