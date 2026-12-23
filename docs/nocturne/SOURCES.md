# Fontes e rastreabilidade

Os arquivos de guia presentes em `references/` são cópias locais fornecidas pelo usuário neste checkout; são untracked e permanecem fora das alterações desta reconstrução. Consultar o usuário quando uma fase precisar de material que não esteja presente. Os títulos e descrições abaixo identificam material, não reproduzem seu conteúdo.

| ID | Documento fornecido | Mecânicas que pode apoiar | Situação de redistribuição |
|---|---|---|---|
| REV | `references/nocturne_reverse_engineering_dsp.md`, resumo de achados até 21/12/2026 | NON, AISCR, BAD, limites e métricas reportadas | Legível; é um resumo sem módulo executável, tabelas NON completas ou sequências AISCR |
| SKILL | Spell/Skill List, atribuído a CarbunkleFlux | Catálogo e descrição de habilidades | Sem licença permissiva explícita; manter original com usuário |
| PROTAG | Protagonist Skills FAQ, Matt Redding | Habilidades do protagonista | Aviso explícito restringe duplicação e hospedagem |
| BEST | Bestiary v1.00, autoria atribuída no documento | Inimigos, níveis, habilidades, locais | Sem autorização explícita; manter original com usuário |
| ENC | Demon / Encounter List v1.0 | Encontros e dados de inimigos | Sem autorização explícita; manter original com usuário |
| SOLO | MC Only / Hard Difficulty / TDE Challenge | Estratégias e casos de chefes | Sem autorização explícita; manter original com usuário |
| XP | Discussão de fórum sobre distribuição de XP | Hipóteses sobre experiência de membros ativos/inativos | Conteúdo de fórum atribuído a participantes; manter original com usuário |

## Uso nesta auditoria
- Os arquivos de guia listados acima estão presentes em `references/` como arquivos locais fornecidos no checkout. Foram consultados sem alteração; não os incluir em staging.
- `demon-encounter-list.md` L88–110: guia descreve um ponto manual por level do Demi-Fiend, um ponto aleatório por level de demônio com atributo preferido, cap base 40 e demônios mais lentos. Dá multiplicador aproximado `(160-Lv)/60`, e scaling 10/13 para `DF > eLv+5` e 5/9 para `DF > eLv+11`. São dados do guia, não documentação oficial; o multiplicador é explicitamente aproximado.
- `demon-encounter-list.md` L882: Watchful concede XP na reserva equivalente a 50% do que recebem personagens ativos. A fração tem suporte direto nesse guia.
- `demon-encounter-list.md` L3606: os números de XP por encontro são valores mínimos e fazem referência ao caso 5/9; não são uma tabela universal de recompensa DSP.
- `experience-distribution.md`: discussão comunitária incerta. Um relato sugere XP igual aos ativos e diferença de XP relativa ao nível, mas não dá fórmula geral; outro corrige o nome Growth para Watchful e menciona metade, corroborando o valor do guia, mas o guia é fonte mais forte. Não sustenta 5% por nível, cap 25–200%, nem chefe ×5.
- Fato de código: antes desta fase o catálogo/instância não distinguia roster pertencente ao jogador de inimigos persistidos. A fase introduz `playerOwned` e o marca na fronteira real `Service::startBattle`; saves sem campo assumem player-owned. Esta compatibilidade conserva instâncias antigas, mas sua proveniência ambígua não pode ser reconstruída sem informação anterior.
- `spell-skill-list.md` e `protagonist-skills.md`: orientar nomes, custos e comportamento; não provam os dados DSP atuais.
- `protagonist-skills.md`: descreve Focus e Pierce, incluindo que Pierce supera defesas físicas como null/drain e continua respeitando Repel/Tetrakarn; o guia associa aquisição a Marogareh/Magatama, sem nível de personagem aplicável ao DSP. Aplicação e nível 80 são decisão DSP.
- `bestiary.md` e `demon-encounter-list.md`: confrontar níveis, aparições e encontros, distinguindo jogador, inimigo e chefe.
- `demon-encounter-list.md`, tabelas de bosses da Mantra HQ e do encontro tardio: registram Thor HP/MP 2000/3000 e depois 8000/3000; Dante 2400/3000 e depois 5000/3000. Sustentam somente os quatro pares de vitals usados na policy; não fornecem perfil DSP completo nem justificam nível, atributos ofensivos, skills ou afinidades por aparição.
- F10: `demon-encounter-list.md` e `bestiary.md` organizam inimigos/encontros por áreas, incluem revisitas pós-evento e observam que o tempo/frequência varia; não entregam tabela de odds completa nem ligação de áreas ao cenário DSP. A banda -8/+3, os máximos de grupo por faixa de level e budget coletivo `DFLevel × count` são decisões/contratos DSP, não fatos de Nocturne. A sequência de bosses é confirmada apenas como código/dados DSP; o guia sustenta aparições documentadas específicas de Thor/Dante usadas em F8.
- F9: nenhum dos guias locais descreve escalas de personagens crossover externos. Os arquivos de personagem são a única fonte disponível para suas stats, affinities, skills e progressão DSP; alterações por franquia não foram inferidas. D-026 registra a decisão de manter esses valores sob o contrato comum.
- O arquivo `nocturne_reverse_engineering_dsp.md` foi reposto pelo usuário e está legível. Usar apenas seus resultados e limites: NÃO há matrizes/tabelas NON completas, semântica exata de seletores, sequências AISCR, IDs/limiares de chefe nem fonte executável do módulo independente. Não iniciar investigação nova de binários. O resumo orienta aproximações; não sustenta alegação de reprodução exata.
- As fórmulas de hit chance da F4 vêm do código DSP anterior à extração e são preservadas como aproximação local; não há fonte de guia consultada nesta mudança que confirme seus coeficientes.
- Auditoria local somente leitura dos JSON: 266 arquivos de personagem; enumerações e intervalos acima foram contados nos dados atuais. São fatos do catálogo DSP, não fonte de Nocturne.
- F2 usa apenas contratos observados no código: `TeamBattleController` e `Service` são fonte para eventos, deferral e relatório. O teste de fluxo não atribui regras novas ao jogo original.

## Regras de uso
- Cada afirmação de regra recebe um ID de fonte e grau de confiança: confirmado, corroborado, incerto ou decisão DSP.
- Não inferir números exatos de comentários opinativos sem outra confirmação.
- Para material sem licença de redistribuição, escrever resumos técnicos próprios e incluir URL/atribuição bibliográfica quando identificáveis.
- Confirmar URLs e metadados bibliográficos antes de usá-los como citações permanentes; anexos não fornecem todos os links.

## Regras de combate F4–F5
- F4 registra como comportamento DSP confirmado as fórmulas observadas em `Core.cpp` antes da extração; nenhuma fonte de guia consultada confirma os coeficientes. `D-016` é preservação de comportamento DSP, não reconstrução matemática confirmada de Nocturne.
- Fichas locais como `NagaRaja.json`, `Nozuchi.json`, `Shiisaa.json`, `Valkyrie.json`, `Sarutahiko.json` e `AraMitama.json` marcam `counter` com `nocturneUnsupported: true`; esse marcador e ausência de handler são fatos locais. Semântica original de counter fica sem suporte documental nesta fase.
- F5 usa os valores weak/resist/null/repel/drain observados no catálogo e no caminho runtime. Não atribuir multiplicadores do DSP como valores originais sem fonte; esta iteração apenas preserva o cálculo existente.

- PROTAG, seção Pierce: descreve bypass de defesas inferiores a Repel e respeito a Phys Repel/Tetrakarn. Sustenta apenas essa exceção geral; não especifica wards DSP (Tetraja), ordem entre wards/barreiras e Pierce, nem a afinidade elemental especial do DSP.
- `spell-skill-list.md` menciona custos Press Turn qualitativamente, mas não contém uma tabela formal reproduzível de todos os estados Normal/Pass/Bonus/Penalty/EndPhase. A transição detalhada e agregação multi-alvo registradas em MECHANICS são comportamento/decisão DSP confirmado no código, não atribuição ao original.
- Catálogo e runtime locais confirmam labels de affinity, modificadores Full Diamond Set/Snow Ward/Physical Resistance, barreiras de um ataque, `ignoreResistance`, e Pierce. A matriz numérica foi preservada do Core; sem guia que confirme multiplicadores exatos.
- F6: stage -4..+4, fator 0.15 por estágio e a extensão do cap inferior para evasão pessoal são decisões DSP/valores existentes no core. Nenhuma referência consultada nesta mudança confirma esses coeficientes para Nocturne.
- F6: os skillDetails e itens locais declaram delta de stage, não timer. `spell-skill-list.md` corrobora que buffs podem precisar de renovação, sem duração numérica adotada aqui. D-022 mantém battle-scope; ordem de decremento e durações de estados são contratos DSP implementados, não regra atribuída ao original.
- F7 (fato de catálogo/runtime): contagem local de 266 arquivos e 1.785 `skillDetails`; 419 marcadores `nocturneUnsupported`, todos em passivas. O teste do loader protege esse contrato, sem afirmar que passivas marcadas estejam implementadas.
- F8 usa BEST para confrontar níveis de inimigo por aparição, sem misturá-los com perfis de compêndio. Pixie level 2 do guia concorda com a ficha DSP level 2. BEST dá `Level: ?` para o boss Matador; portanto o level 30 de seu perfil `compendium` não confirma o boss. Contagens/profileType/minLevel são fatos JSON locais.

- F11: requisitos de disponibilidade, persistência de progressão e recuperação sem softlock vêm do roadmap/brief do usuário. Nenhum guia disponível estabelece um comando do DSP, taxa de revive ou semântica de IDs/saves. A inclusão de derrotados, filtro de espécie e revive de 100% no comando são decisões DSP D-028. Os efeitos `reviveRate` declarados no JSON orientam o revive em batalha.

- F11 validada por CTest Linux: 71/71, roster 266/266. Disponibilidade e revive são decisões DSP orientadas pelo requisito do usuário, não alegações sobre Nocturne. F12: o resumo REV só sustenta descrição conceitual NON; catálogo executável, pares de condição/ação, pesos e semântica integral continuam indisponíveis.

- F12: resumo REV, seção 3, apenas descreve o algoritmo conceitual NON de primeiro par válido, pesos relativos e rejeição. As tabelas, dados de AI e semânticas de seletores não estão no checkout. A policy DSP e scores/limites observados em `CombatAI::choose` são fatos do código; não decorrem dos guias.

- F12 validada: CTest Linux 72/72 em 2.413,65 s; roster 266/266 em 1.708,20 s. Isso verifica apenas a policy DSP e a integração coberta, não NON original.
- F13: `nocturne_reverse_engineering_dsp.md`, §§5 e 10, afirma quatro chefes com cobertura AISCR parcial e explicitamente não fornece sequências completas, thresholds, pesos/IDs nem o módulo/catálogos. `solo-hard-boss-behavior.md` é guia comunitário de estratégia; `bestiary.md` lista dados/habilidades, não tabelas executáveis de decisão. Não extrapolar esses textos para scripts.

- F13: a inspeção local das quatro fichas confirma somente `physical`; o teste `nocturne-boss-ai-fallback` cobre a policy genérica. O resumo AISCR e o guia solo não sustentam sequências exatas. O estado “fallback DSP concluído” é uma decisão de cobertura do DSP, não reconstrução do Nocturne.

- F14: os números 16/16 em 32 duelos e 8/8 microcampanhas são observações geradas pelo teste DSP seedado; não vêm de guia e não estimam campanha completa. F15: CTest Linux 74/74, roster 266/266; Windows/manual pendentes.


- Regra de campanha de 2026-12-23 (fonte: instrução explícita do usuário, não guia Nocturne): apenas Demi-Fiend disponível no começo; protagonista obrigatório no Time A; morte retorna ao último chefe vencido e remove progresso posterior. O limite de summon pelo nível-base do Demi-Fiend é uma decisão DSP documentada em D-033.
- A campanha/checkpoint e o bloqueio de level foram verificados no runtime de `Service`, `ServiceCombat`, `ServicePersistence` e `ServiceSimulation`; o comportamento não é atribuído aos guias Nocturne. Flags de benchmark controlado e catálogos sem protagonista só afetam harnesses/fixtures isolados.
- Validação final da correção: CTest Linux 75/75 e `Roster rendering: 266/266 passed`; a fonte da regra de campanha continua sendo o requisito explícito do usuário. Nenhuma pesquisa externa foi usada.
- Remoção corretiva: IDs excluídos e whitelist vêm da solicitação explícita do usuário, não de guia. O inventário 251 JSON/250 elegíveis e a filtragem de restore são fatos observados no checkout/runtime; não usar a antiga contagem 266 como estado atual. ENC/BEST seguem como fontes para a próxima fase C, que ainda não está implementada.
## Auditoria corretiva (2026-12-23)

- `bestiary.md` (BEST): tabelas por área com nível, HP/MP, kit, affinity e classificação de boss; usado para progressão regional e perfis. Ex.: Pixie inimiga na seção inicial e Forneus/Matador/Thor nas seções de chefe. Dados do guia precisam ser separados de perfis DSP.
- `demon-encounter-list.md` (ENC): fonte mais completa presente para regiões e sequências de encontros, dados de inimigos/chefes e regras gerais. L12–36 enumera regiões; L44–110 descreve fundamentos e XP scaling; L2619–2789 e L3280–3304 contêm tabelas de encontros/chefes, inclusive as duas fases dos finais e os Hallel. Ainda é necessário mapear os intervalos exatos por chefe/aparição durante H.
- `spell-skill-list.md` (SKILL): entradas individuais com tipo, custo/efeito e observações de habilidades; consultá-lo por skill antes de implementar, sem copiar o guia.
- `protagonist-skills.md` (PROTAG): habilidades do Demi-Fiend, estratégia/avaliação; Pierce documentado como atravessando resistências físicas abaixo de repel e não barreiras. Observações avaliativas não são fórmula universal.
- `solo-hard-boss-behavior.md` (SOLO): walkthrough de uma estratégia de dificuldade Hard e protagonista solo. Útil como evidência comunitária de perfis/táticas observadas, mas não demonstra política universal de IA.
- `experience-distribution.md` (XP): discussão comunitária de fórum, não guia primário. Relata mesma XP para aliados ativos; reconhece incerteza na fração de reserva. Não deve definir curva isoladamente.
- A versão atual de `nocturne_reverse_engineering_dsp.md` está legível, 12.748 bytes; §§5 e 10 deixam claro que não há sequências AISCR completas no resumo. A própria ENC fornece kits/vitals dos chefes finais; não atribuir a AISCR lacunas que os guias resolvem.
- Todos os arquivos acima estão no checkout como guias fornecidos pelo usuário e untracked. Foram lidos sem edição; não stage/commit junto às mudanças da reconstrução sem solicitação separada.
- Fato de checkout contado por script Python somente leitura: `catalog/characters/*.json` = 266, 266 IDs únicos, zero erro de parse. Os 15 IDs removidos aparecem em `catalog/demons.json`; `ProtagonistMosca` existe como JSON. Estes são dados DSP, não evidência de Nocturne.
- Referência rastreável da auditoria: [CORRECTIVE_TRACEABILITY.md](CORRECTIVE_TRACEABILITY.md).

## Fase C corretiva — pools regionais
- **ENC, `demon-encounter-list.md`, Contents L12–36 e Encounter List A05 a partir de L3586:** fonte principal para ordem de áreas e formações. O trecho de Hospital começa em L3620; Shibuya L3774; Great Underpass L3939; Ikebukuro L4018; Nihilo L4191; Kabukichou L4293; Tunnel L4529; Asakusa L4657; Obelisk L4725; Yoyogi L5005; Amala Temple L5162; Mifunashiro L5342; Diet L5461; Tower L5560. As seções da mesma área têm revisitas/condições; juntá-las em capítulos é decisão DSP.
- **BEST, `bestiary.md`:** corrobora regiões e espécies, mas não fornece no checkout probabilidades de todos os encontros.
- **Fato de catálogo:** `catalog/nocturne-import-report.json` marca Will o' Wisp, Mou-Ryo, Lucifer, Shadow, Phantom e Specter como excluídos; não foram reintroduzidos. `catalog/nocturne-encounter-stages.json` limita-se a IDs individuais disponíveis e elegíveis.
- **Decisão DSP:** transições por chefes Forneus/Matador/Thor/Mizuchi/Sakahagi/Surt/Mada são marcos lineares adotados para esta campanha. A ordem regional vem do guia; a equivalência exata de cada vitória a uma flag interna do jogo não é afirmada.

## Validação final da Fase C e inventário de D
- Build Linux completo e CTest integral final 77/77 em 2.611,82 s; `LastTest.log` indica `Roster rendering: 250/250 passed` em 1.801,64 s. A saída CTest inclui todos os 77 testes; `DSP_ROSTER_FILTER` foi removido.
- O inventário de Fase D é derivado dos JSONs locais: 55 fichas com proveniência `nocturneSource` ausente e não auxiliares. Isso identifica apenas conteúdo crossover/sem proveniência Nocturne declarada, não confirma equivalência de franquia nem balanceamento.
- Conferência direta das formações do Hospital em ENC A05 L3620–3765 mostrou Kodama/Will o' Wisp nos corredores e Preta, Shikigami, Hua Po em anexos do Hospital. Stage 0 agrega essa região antes de Forneus; Will o' Wisp continua ausente por exclusão do catálogo, não por filtro de capítulo.
- Validação final após essa correção: CTest 77/77 em 2.568,72 s; roster 250/250 em 1.723,55 s.

## Fase D corretiva — perfis crossover
- Não foi encontrado guia crossover local nem tabela canônica para os personagens de outras franquias. Seus `baseStats`, afinidades, skillDetails, unlocks e gearProgression vêm exclusivamente dos JSONs DSP; não são fatos de franquia nem Nocturne.
- `demon-encounter-list.md`, A05, sustenta apenas a preservação da ordem relativa dos encontros originais e o estágio 0 de Hospital. Não sustenta stats ou ranks crossover.
- A ausência de `nocturneSource` é evidência de metadado ausente, não proveniência crossover. O relatório local de importação identifica o elenco Nocturne importado, mas Alice não aparece em seu perfil canônico; por isso ela fica explicitamente ambígua e fora do pool de capítulos.
- O critério de estágios 1–7 e deslocamento por HP-base elevado é decisão DSP para crossover, registrada em D-047; nenhuma ficha original Nocturne é alterada.
