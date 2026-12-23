# Matriz de progressão lógica dos encontros

Estado: rascunho de Fase C (2026-12-23). A tabela converte as regiões listadas nos guias em capítulos lineares do DSP, que não possui exploração geográfica. Não é ainda um pool ativo do runtime.

**Fonte primária:** guia fornecido `references/demon-encounter-list.md` (ENC), índice L12–36, notas de progressão L1318–1645 e Encounter List A05 a partir de L3586. **Corroboração:** `references/bestiary.md` (BEST), áreas [001]–[040]. Prefixos e níveis são dados do guia, não afirmações sobre a ficha atual do DSP. Chefes opcionais/fiends permanecem ramificações opcionais, não substitutos de chefes da história.

| Etapa lógica DSP | Regiões originais (ordem do guia) | Espécies/encontros originais confirmados nas tabelas | Chefes originais associados nas tabelas | Estado de seleção DSP |
|---|---|---|---|---|
| C0 — Hospital | Shinjuku Medical Center | Kodama e Will o' Wisp no lobby/corredores; Preta, Shikigami e Hua Po em anexos/áreas internas antes de Forneus. Wisp está excluído do catálogo importado | Forneus (500 HP / 200 MP na tabela ENC) | Implementado: pool agrega as formações do Hospital antes do marco Forneus; nível não libera outras regiões |
| C1 — Primeiro setor urbano | Shibuya → Amala Network (temporário) → Ginza → Harumi Warehouse → Great Underpass of Ginza | Shibuya inclui Pixie, Kodama, Preta, Shikigami, Hua Po, Datsue-Ba, Slime e Chatterskull (alguns desses também aparecem no Hospital); Ginza inclui Jack Frost/Apsaras/Lilim; Great Underpass inclui Slime, Sudama, Nozuchi, Blob, Fomor, Chatterskull e Isora. Wisp e Mou-Ryo não existem no catálogo DSP importado | Matador (1000/500) em Great Underpass | Implementado como pool regional agregado; C0→C1 avança por checkpoint original, não só por level |
| C2 — Ikebukuro e assembleias | Ikebukuro → Mantra HQ → Assembly of Nihilo | Manikin, Yaka, Bicorn, Inugami, Nekomata, Momunofu, Oni, Pyro Jack, Taraka, Orthrus e Badb Catha aparecem nas tabelas da área | Orthrus, Yaksini, Thor e Daisoujou em entradas do setor; Berith/Kaiwan/Ose constam na tabela de Nihilo | Implementado como pool agregado; entradas temporárias são fundidas no capítulo DSP |
| C3 — Prisão e túnel | Kabukichou Prison → Ikebukuro Tunnel | Preta, Yaka, Raijuu, Pisaca, Naga, Mizuchi, Yaksini; depois Sudama, Blob, Kelpie, Black Ooze, Shikome, Nue, Mothman e Sarutahiko | Hell Biker e Mizuchi na prisão; Kin-Ki, Sui-Ki, Fuu-Ki e Ongyou-Ki no túnel | Implementado como pool agregado; grupo dos quatro Oni continua encontro de chefe |
| C4 — Asakusa e Obelisk | Asakusa → Obelisk | Sudama, Black Ooze, Pisaca, Shikome, Nue, Orthrus, Sarutahiko, Titan; no Obelisk, Koppa Tengu, Dis, Karasu, Incubus, Succubus, Baphomet, Eligor, Berith, Arahabaki, Phantom, Ongkhot e Pazuzu | White Rider e Red Rider em Asakusa; Moirae, Mara e Black Rider listados no setor Obelisk/rotas associadas | Implementado; Fiends seguem pools/boss locks próprios, sem substituir progressão principal |
| C5 — Retorno de Amala e templos | Amala Network 2 → Yoyogi Park (segunda visita) → Amala Temple → Mifunashiro → Yuurakuchou Tunnel | Network 2 inclui elementais, Mitamas, Phantom e Legion; Yoyogi inclui High Pixie, Pyro Jack, Kelpie, Troll, Setanta, Oberon e Titania; templos/túnel elevam níveis e kits conforme as tabelas | Specter x6; Girimehkala, Sakahagi, Harlot, Black Frost; Futomimi e arcanjos; Trumpeter | Implementado como capítulo agregado; revisitas/follow-ups não são geográficos no DSP |
| C6 — Diet Building | Diet Building | Jinn, Purski, Efreet, Kaiwan, Loa, Queen Mab, Decarabia, Cerberus e Girimehkala | Surt e Mada (a tabela seguinte registra as fases finais do arco) | Implementado; estágio vem de checkpoint, nunca de composição da equipe |
| C7 — Torre e final | Tower of Kagutsuchi | Purski, Decarabia, Throne, Tao Tie, Yurlungur, Cerberus, Flauros, Gurr, Legion, Shadow, Queen Mab, Lilith, Nyx, Abaddon, Aciel, Surt, Mot, Girimehkala, Mada e Rangda | Ahriman (duas fases), Thor (aparição posterior), Noah (duas fases), Baal Avatar com Ose/Flauros Hallel e Kagutsuchi (duas fases); Lucifer aparece na tabela de chefe final | Implementado como pool final elegível; kit completo dos chefes é Fase H |
| C8 — Conteúdo paralelo | Labyrinth of Amala (Kalpas) e Bandou Shrine | Os guias marcam Kalpas/Fiends como conteúdo opcional e Bandou condicionado a itens/evento próprio | Fiends e encontros de Kalpa; não são pré-requisito para a rota principal do DSP | Não representado em pool separado; conteúdo opcional não vira pré-requisito e estágio 7 é a Tower; flags de Magatama/fusão não são simuladas |

## Regras de integração previstas

- A seleção deverá receber uma etapa explícita derivada do progresso persistido/checkpoint e usar o nível do Demi-Fiend somente como critério secundário dentro do conjunto daquela etapa.
- O roster de um capítulo será a união dos encontros originais documentados que o catálogo DSP realmente representa. Uma espécie ausente poderá ser substituída somente por candidato equivalente documentado/decidido, sem apagar outros encontros originais.
- Crossovers serão adicionais e terão etapa própria por perfil; não entram nos pools Nocturne originais nem alteram stats, habilidades, chefes ou sequência originais.
- `ProtagonistMosca`, IDs aposentados, chefes exclusivos de arena e variantes sem perfil convencional ficam fora do encontro comum.
- A tabela de encontros A05 declara estar incompleta e explica que follow-up é variável; o DSP não tentará reproduzir áreas geográficas ou encadeamentos dependentes de exploração. Isso é limitação estrutural registrada, não certeza sobre cada encontro do jogo.

## Pendências de C

1. Extrair do A05 as formações comuns por região e relacionar cada nome aos IDs existentes no catálogo.
2. Distinguir encontro comum, boss, fiend opcional, visita pós-evento e aparição repetida.
3. Auditar `Service::bossEncounters` contra ordem regional e decidir a integração como dados de estágio, sem remover chefes existentes sem justificativa.
4. Definir e persistir o índice de etapa da campanha usando os checkpoints; testar load/save, vitória/derrota e progressão monotônica.
5. Criar policy pura de elegibilidade por etapa e migrar o harness para seeds fixas.
6. Só então declarar a Fase C concluída após build, CTest integral e verificação do elenco ativo.

## Implementação runtime C (2026-12-23)

- A matriz é carregada de `catalog/nocturne-encounter-stages.json`; somente os IDs presentes no catálogo, elegíveis para combate e explicitamente mapeados podem entrar em encontro aleatório comum. `ProtagonistMosca` e crossovers ficam fora. A seleção por level só opera depois do filtro de etapa.
- Checkpoint inicial corresponde à etapa 0. A vitória/checkpoint de Forneus, Matador, Thor, Mizuchi, Sakahagi, Surt ou Mada avança a etapa de forma monotônica; checkpoints persistem `campaignStage`. Saves antigos sem o campo derivam do boss persistido se conhecido, ou começam no capítulo 0.
- Etapas agregam áreas, visitas e variantes descritas em A05. Não preservam as odds por sala, encontros follow-up, caminhos de mapa ou todos os requisitos opcionais; estes itens são limitações DSP explícitas.
- O mapeamento usa apenas candidatos canônicos existentes. A05 não prova equivalência de dificuldade de um substituto crossover; nenhum foi introduzido nesta fase. Espécies ausentes no catálogo permanecem ausentes.

### Pendências deliberadamente mantidas para fases posteriores

- A auditoria D deverá revisar perfil/role de cada espécie e abrir uma etapa de crossover só quando a ficha e a dificuldade forem justificadas.
- H deverá reconstruir kits e sequências de chefes; a matriz não converte presença em uma área em ficha de boss validada.
- L deverá testar uma campanha completa; a policy regional não prova, por si só, que todos os capítulos podem ser concluídos.

## Adições crossover por etapa (decisão DSP, Fase D)


A etapa 0 permanece com a lista original do Hospital. As espécies abaixo são acréscimos de encontros comuns; sua disponibilidade segue o gate de campanha, level e regras comuns do runtime. Não substituem formações originais.


| Etapa | Perfis crossover elegíveis |
|---:|---|
| 1 | `Zombieman`, `ShotgunGuy`, `MinecraftZombie`, `Imp`, `LostSoul`, `Squirtle`, `Steve` |
| 2 | `Chaingunner`, `Pikachu`, `Snowman`, `Spider`, `Pinky`, `MrGameAndWatch`, `CaveSpider`, `Creeper`, `Mario`, `Luigi`, `Spectre` |
| 3 | `ROB`, `Revenant`, `Sheik`, `Arachnotron`, `ToonLink`, `Marth`, `ZombiePigman`, `Cacodemon`, `Link`, `Crash`, `Sonic` |
| 4 | `Blaze`, `Charizard`, `Ghast`, `CaptainFalcon`, `Samus`, `DonkeyKong`, `HollowKnight`, `Enderman`, `SolidSnake`, `Zelda`, `BaronOfHell`, `HellKnight`, `Mancubus` |
| 5 | `MetaKnight`, `DoomMarine`, `IronGolem` |
| 6 | `Bowser`, `ArchVile`, `Ganondorf` |
| 7 | `Wither` |

Bosses crossover permanecem em sequência/gate próprio, fora do pool comum: `Cyberdemon`, `EnderDragon`, `Herobrine`, `MasterHand`, `SpiderMastermind`.

`Alice` continua sem colocação: `nocturneSource` está ausente e as referências locais não confirmam os dados/aparição da ficha; ausência de marcador não é evidência suficiente para reclassificá-la como crossover.
