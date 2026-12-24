# Auditoria de declarações `nocturneUnsupported`

Inventário derivado somente de `catalog/characters/*.json` após remover os IDs selecionados pelo usuário. Isso não trata nomes de habilidades como prova de que o efeito está implementado. Contagens nesta revisão: 199 declarações, 51 IDs distintos, todas com `effect: passive` e `nocturneUnsupported: true`. Na Fase corretiva G, 54 declarações de afinidades foram habilitadas e removidas deste inventário.

## Categorias e destino

| Categoria | IDs ainda marcados | Tratamento / motivo |
|---|---|---|
| Kagutsuchi ausente do DSP | `bright might`, `dark might` | Guia vincula os críticos garantidos à fase Full/New Kagutsuchi. O DSP não representa essa fase; Press Turn não substitui Kagutsuchi. Limitação concreta de estado ausente. |
| Exploração/campo ausente | `estoma`, `life refill`, `lightoma`, `liftoma`, `lucky find`, `mana refill`, `riberama`, `trafuri` | Guias descrevem encontros, caminhada, luz/teleporte de campo, fuga e itens no mapa. DSP atual não tem tick de exploração nem tela de mapa que possa executar esses efeitos. Não simular em combate. |
| Negociação/recrutamento ausentes | `arbitration`, `beckon call`, `begging`, `beseech`, `brainwash`, `charisma`, `dark pledge`, `detain`, `flatter`, `haggle`, `intimidate`, `kidnap`, `kinspeak`, `loan`, `makatora`, `nag`, `persuade`, `plead`, `preach`, `sacrifice`, `scout`, `seduce`, `soul recruit`, `threaten`, `trade`, `wooing` | O DSP não possui conversa de recrutamento nem negociação por turno. Não reclassificar essas habilidades como combate. `makatora` transfere MP fora de batalha conforme SKILL; sem inventar um comando de campo nesta fase. |
| Efeito ativo ou especial não suficientemente especificado nas referências disponíveis | `analyze`, `death pact`, `god's bow`, `kamikaze`, `last resort`, `maiden's plea`, `mischief`, `provoke`, `raidou the eternal`, `raptor guardian`, `replicate`, `stone gaze`, `stone hunt`, `tekisatsu`, `wine party` | Os guias encontrados listam alguns nomes em bestiário/encontros, mas não dão semântica/custo/alvo/condições suficientes para um handler fiel. `analyze` ainda carece do fluxo de UI/informação que exponha a ficha; nomes de ataques de chefe ficam sujeitos à auditoria H. Não inventar semântica a partir do nome. |

## Implementações removidas da lista

O catálogo ativo também executa 54 declarações de afinidade em 46 perfis: Anti/Void/Drain/Repel para físico, fogo, gelo, eletricidade, força, light/expel, dark/death, curse, mind e nerve. Resolução categórica e limites estão em `MECHANICS.md`; os detalhes são uma aproximação DSP de acordo com D-059. Outras implementações sem marcador são listadas na fase F acima. “Sem marcador” por si só não é evidência de fidelidade.

## Fonte e manutenção

- Fatos de catálogo: os totais e IDs acima são gerados dos JSONs ativos, não são dados de Nocturne.
- Referências: `protagonist-skills.md`, `spell-skill-list.md`, `bestiary.md`, `demon-encounter-list.md`. Os guias descrevem determinados efeitos; apenas nomes em tabelas não sustentam fórmula ou comportamento.
- Não inclui `ProtagonistMosca`, que é uma ficha auxiliar excluída do elenco de combate, nem os 15 personagens removidos.
- Atualizar este inventário após cada implementação da Fase F, G ou H e testar o resultado no runtime. Não relaxar o loader para silenciar pendências.
