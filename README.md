# Demon Summoning Program — DSP 0.4
[Guia do painel e notas da versão](docs/GUIA.md) · [Inventário dos personagens](docs/RECURSOS.md)

C++20, Qt 6, OpenGL, Assimp e GLM. Windows x64 é a distribuição principal.

## Atualizar da versão anterior

**Encerre o DSP antigo antes de abrir esta versão.** No prompt antigo, digite `quit`,
ou use o botão direito em um personagem e escolha Encerrar DSP. Extraia o novo ZIP
inteiro para uma pasta nova; mantenha EXE, DLLs, plugins, modelo e texturas juntos.
Uma janela antiga que continue aberta pertence ao processo antigo.

## Executar no Windows

Abra `DSP.exe` e digite:

```text
summon JackFrost 2
```

Em qualquer modo, comece o arraste com o botão esquerdo no peito do personagem.
Não é preciso executar `mode move`. Arrastar nunca dispara hurt, exorcise, victory
ou um menu; essas ações de clique só ocorrem ao soltar sem arrastar. O botão direito
abre as opções nos pixels visíveis. As partes transparentes deixam os cliques
chegarem às janelas atrás do personagem. Posições ficam limitadas à área disponível do monitor.

Outros comandos:

```text
help
list
list-active
info JackFrost
attack ID
hurt ID
victory ID
exorcise ID
move ID 100 200
mode normal
battle-team ID_A ID_B ID_C ID_D vs ID_E ID_F ID_G ID_H
battle status
battle stop
random
random status
battle ID_A ID_B auto
favorites add JackFrost
ask Como funciona o gelo?
search previsão do tempo
timer 60 Hora de descansar
remind 3600 Beber água
note add Ideia para amanhã
notes
config set restore true
config set frequency 20
config set personality '"quiet"'
status
quit
```

Use IDs completos de `list-active`. Sem argumentos, o programa abre `DSP>`.
`quit` encerra também o renderizador; fechar somente o terminal pode deixar os
personagens ativos. O processo é iniciado uma vez e recebe comandos por IPC local.
No Windows, execute `DSP.exe quit` no terminal ou encerre pelo menu do personagem.

## Perguntas: somente navegador

**Não há integração com modelos de IA, local ou externa.** Não há cliente HTTP de
perguntas, configuração de modelos, provedor, autenticação ou chave de API.
`ask PERGUNTA` e `search TERMOS` abrem uma pesquisa DuckDuckGo no navegador padrão,
com os termos fornecidos. O programa não gera respostas nem lê o resultado.
O menu Pesquisar pergunta no navegador oferece o mesmo fluxo.

As configurações antigas que não existem mais são descartadas ao carregar e o
arquivo é salvo limpo na inicialização, preservando favoritos, posições, notas e
outras opções reconhecidas. Não há download de modelos ou execução de respostas.
O único uso do Qt Network pelo código do aplicativo é a comunicação local
QLocalServer/QLocalSocket. Não é uma conexão com serviços de perguntas.

## Novas animações da versão 0.4

- Hurt: cabeça levemente abaixada, duas mãos e os dois pés para a frente.
- Attack: recuo curto de preparação, avanço rápido com um tapa de mão aberta e
  retorno à postura neutra.
- Victory: dois pulos curtos de frente, abrindo os dois braços. O segundo pulo é
  menor e antecede o retorno à postura neutra.
- Exorcise: o selo inteiro entra na máscara da janela, com margem nas laterais;
  ações também dispõem de uma área visual maior que a silhueta estreita do idle.

Os movimentos foram criados e bakeados no Blender. `tools/pose_motion.py` usa
rotações e solução geométrica de dois segmentos, preservando os comprimentos do rig.
`tools/validate_motion.py` confere o recuo, o avanço do tapa e os dois pulos.
O teste `dsp-visual-animation-tests DIRETÓRIO` renderiza 180 frames e captura o selo
na janela real; `tools/validate_visual.py DIRETÓRIO` verifica bordas e cobertura.

## Funcionalidades mantidas

- Jack Frost real fornecido pelo usuário, sem modelos fictícios.
- Múltiplas instâncias com IDs de até cinco caracteres, posição e estado independentes.
- Idle e selo originais, mais attack/hurt/victory/exorcise com keyframes do Blender.
- Modos de clique, menu direito, atalhos locais e movimentação sempre disponível.
- Batalhas automáticas entre times de até quatro demônios com Press Turn, IA tática, afinidades, condições, cura e estágios de atributos.
- Encontros e animações aleatórias ativos desde a abertura.
- Notas, lembretes, temporizadores, favoritos e restauração opcional.
- Busca limitada de nomes de arquivos e abertura de documentos no aplicativo padrão.

Atalhos Alt+1..7 valem na janela ativa; não há atalhos globais. Volume é uma opção
reservada e áudio não foi implementado. Não há serviço, autostart ou pedido de UAC.

## Configuração e privacidade

`status` informa o diretório Qt AppDataLocation com `config.json` e `daemon.log`.
`DSP_DATA_DIR` pode apontar para uma pasta acessível, inclusive dentro da distribuição.
Salvamento usa QSaveFile e snapshots periódicos. A restauração de instâncias começa
desativada; favoritos/notas/lembretes são persistidos independentemente.
Lembretes vencidos são entregues quando o processo estiver ativo ou voltar a abrir.
Não existem comandos de alteração ou exclusão de arquivos externos.
`files DIRETÓRIO TERMO` não segue links simbólicos e limita tempo e quantidade.
`open CAMINHO` aceita documentos permitidos e não executáveis.

## Compilar e testar

CMake >=3.21, C++20, Qt >=6.4 (Core/Gui/Widgets/OpenGL/OpenGLWidgets/Network), Assimp,
GLM. Blender não é necessário para executar ou compilar os assets já entregues.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure
./build/dsp-desktop-tests
```

O teste desktop requer uma sessão X11 ou Windows: abre duas janelas, injeta eventos
de mouse nos widgets e testa arraste em todos os sete modos, independência, limites
 e clique sem movimento. Intercepta URLs no Qt para testar perguntas sem abrir
navegador externo. Não requer rede, modelo ou provedor.

`tests/integration.py` testa Linux; `tests/windows_integration.py` executa os EXEs
reais via Wine. Testes de captura usam Pillow. `tools/validate_assets.py` valida GLB/JSON.
Windows nativo ainda requer validação; a execução Wine não é descrita como teste nativo.

## Distribuir

Windows: `portable/build_windows.ps1`, ou build cruzado com
`portable/mingw-toolchain.cmake` e `portable/package_windows.py`. O pacote não inclui
plugins TLS ou bibliotecas de provedor. Qt Network permanece necessário para named pipes.
Linux: `portable/package_linux.py`; requer sessão X11, glibc compatível com a base
de compilação e driver OpenGL 3.3. Não é um pacote universal para toda distribuição.

## Assets e licenças

DAE, texturas, 16 frames do selo e idle procedural originais preservados.
`animations/JackFrost.blend` e `.glb` contêm as quatro ações novas. O runtime preserva
o DAE/idle e aplica offsets exportados em `clips.json`; redução/fade são efeitos de
renderização. Referências de vídeo não foram fornecidas. Não há alegação de fidelidade
a animações de jogos. Direitos e licenças originais permanecem em `licenses`.

## Encontros aleatórios

Em uma sessão sem instâncias restauradas, o DSP começa com um personagem
sorteado, em repouso. O Random faz um sorteio a cada dois minutos elegíveis,
com 30% de chance de iniciar um combate. O encontro reúne as instâncias vivas
e disponíveis na tela e tenta completar o grupo com novas invocações, dentro
do limite de oito combatentes. Se a luta não puder começar, as invocações
da tentativa são desfeitas. `random status` informa a espera até o próximo sorteio.

## Sprites 2D de Doom

Use `summon Cacodemon` ou `summon Cyberdemon`. O comando `list` lista
todos os IDs, incluindo os 18 personagens 2D. Os sprites usam transparência
e escala sem suavização. O catálogo inclui atributos, afinidades e habilidades por espécie.
O repouso repete a caminhada. Fora de batalha, o sprite olha para a direita.
Em batalha, ele vira para o adversário. A vitória usa quadros próprios quando
disponíveis ou dois pulos verticais em pose fixa. Ataque, dano e derrota
reproduzem os quadros recortados em sequência. O Spectre usa os quadros
do Pinky com transparência. O Wolfenstein SS depende da sua folha de sprites.

Créditos das folhas fornecidas: id Software (Doom e Doom II), Falcon Delta,
Harsh29, Claudcom e Grim / Sprite Database (extração dos sprites).

## Sprites 2D de Shin Megami Tensei II

Foram incluídos 24 personagens das folhas Mazoku, Jarei e Seirei.
Jack Frost está disponível apenas em 3D (`summon JackFrost`). A variante 2D foi retirada. Use `summon Poltergeist2D` para a variante 2D de Poltergeist, quando presente no catálogo.
O catálogo inclui atributos, afinidades e habilidades específicas para os 47 sprites de SMT II.
Créditos das folhas: Atlus (personagens e arte), Martin Mayonnaise (extração).

A folha Tenshizoku acrescenta 23 personagens aos 24 das folhas anteriores.
Metatron e Baphomet são invocados com `summon Metatron` e `summon Baphomet` como sprites 2D.

### Personagens 2D adicionais

Use `summon` com um dos identificadores abaixo. Mario e Mario 8-bit
são entradas separadas.
As fichas usam atributos iniciais comuns e os ataques Physical e Mighty Swing.

`Alice`, `Bowser`, `CaptainFalcon`, `Charizard`, `Chernobog`,
`DonkeyKong`, `Ganondorf`,
`Knuckles`, `Link`, `Lucina`, `Luigi`, `Mario`,
`Mario8Bit`, `MrGameAndWatch`.

Créditos das folhas fornecidas:

| Personagem | Crédito |
| --- | --- |
| Alice | Deathbringer (extração) |
| Bowser | Zach “Zin” Furr |
| Captain Falcon | Infinity's End |
| Charizard | JoshR691 |
| Chernobog | KoharuSprite |
| Donkey Kong | SemiJuggalo |
| Knuckles | SEGA e Sonic Team. Extração por QuadFactor |
| Lucina | Gors |
| Luigi | NO Body (NO Body The Dragon) |
| Mario 8-bit | YUU9991 |
| Mr. Game & Watch | Arthur Butcher |

Os créditos de Mario, Ganondorf e Link seguem as folhas fornecidas.

Segunda leva de personagens 2D, com as mesmas fichas iniciais:

`Marth`, `MasterHand`, `MegaMan`, `MetaKnight`, `Mewtwo`, `Morgana`,
`Pikachu`, `ROB`, `RougeTheBat`, `Samus`, `Sandbag`,
`Sandman`, `Shadow`.

Créditos das folhas fornecidas:

| Personagem | Crédito |
| --- | --- |
| Marth | Glukom, com sprites originais de Shuda extraídos por Deekman |
| Master Hand | Dimpsy |
| Mega Man | GregarLink10 |
| Meta Knight | Angelglory, Nintendo e HAL |
| Mewtwo | Firarae e McBacon |
| Morgana e Sandman | KoharuSprite |
| Pikachu | SemiJuggalo |
| R.O.B. | Nemu (extração) e Tapika (edição) |
| Rouge e Shadow | SEGA e Sonic Team. Extração por QuadFactor |
| Samus | Nintendo e ZinDinTimeYUM |
| Sandbag | BlueFireLion15 |

### Novas fichas e invocações

O catálogo tem 116 personagens, com fichas individuais para 42 personagens
dos três lotes 2D. Os oito novos IDs aceitos por `summon` são `Sheik`,
`SolidSnake`, `Sonic`, `Squirtle`, `Tails`, `ToonLink`, `YoungLink` e `Zelda`.

Créditos das folhas fornecidas: Sheik por Tonberry2k, Solid Snake por
Shinkenmaster (agradecimentos a Unknown, Dez e Tonberry2k), Sonic e Tails
da SEGA e Sonic Team (extração por QuadFactor), Squirtle por JoshR691
(com cabeça por Darkshot), Young Link por GregarLink10 e Zelda por Goldstud.

O DSP procura espaço livre na tela ao invocar um demônio. Se o grupo
não couber, o comando de invocação retorna um erro sem criar parte do grupo.
IDs antigos são convertidos ao carregar instâncias salvas.

Veneno deixa o personagem roxo e causa 5 a 10 de dano por turno dele,
durante 3 a 9 turnos. Sono impede ações por 3 a 9 turnos e exibe
`Z Z Z Z` acima do personagem.

### Formação e ícones de batalha

Use `summon-group Imp Pinky vs Pixie Thor` para invocar dois grupos.
Quando houver espaço, o primeiro fica à esquerda e o segundo à direita.
A mesma formação é tentada ao iniciar uma batalha. Encontros surpresa
incluem todos os demônios presentes e aptos. Com mais de oito na tela,
o sorteio pode gerar outros eventos até que o grupo caiba numa batalha.

As bolas vermelhas aparecem no alto à esquerda e as azuis à direita.
O lado ativo mostra ícones inteiros acesos e meios ícones piscando.
Ações normais e penalidades gastam primeiro os ícones piscantes.
Passar gasta um ícone piscante ou, se não houver, converte um inteiro.
Fraquezas e críticos dão prioridade à conversão de um inteiro.

### Passeio autônomo

`wander on`, `wander off` e `wander status` controlam o passeio global.
`wander ID on` e `wander ID off` alteram uma instância. O menu de contexto
também alterna a opção individual. As opções individuais acompanham os
snapshots quando a restauração está habilitada. Os terrestres caem até a
base da área útil e os voadores podem circular acima da barra de tarefas.

O motor atualiza descanso, deslocamento, queda e pausa em Core. Service
aplica os limites dos monitores e evita aumentar a sobreposição durante
passeios. OverlayWidget mostra o movimento sem interromper a animação
idle quando falta um clipe. O catálogo descobre clipes de locomoção nas
folhas PNG e nos JSON já lidos pelo AnimationLibrary.

### Mobs 3D

IDs: Steve, Eggmobile, Blaze, Creeper, EnderDragon, Enderman, Evoker,
Ghast, IronGolem, MagmaCube, Spider, CaveSpider, Wither e ZombiePigman.
Os modelos fornecidos usam movimentos procedurais de corpo inteiro.
Maldição dos Crânios de Wither causa dano por três turnos. A IA evita
Detonação quando o Creeper é o último membro vivo do time.
