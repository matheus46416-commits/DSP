# Interações personalizadas — acompanhamento

Este é um ponto de trabalho. A meta de 90% ainda está aberta.

O lote de movimentos inclui Mewtwo, Tails, Captain Falcon, Ganondorf,
Knuckles, Jack O'Lantern, Master Hand, Cerberus, Legion, Sandbag,
Solid Snake, Mario, Mario 8-bit, Steve, Meta Knight, Hanged Man, Morgana,
Spider, Arachnotron, Spider Mastermind, Ender Dragon, Eggmobile,
Bowser e o pelotão do Doom. Os efeitos desenhados pelo overlay ainda são
provisórios em vários casos. O pelotão exige os três soldados e produz
disparos visuais. Bowser procura Zelda, mas o resgate ainda não foi implementado.

Verificação deste lote: testes automatizados de controle de movimento,
seleção de alvos, ataque com carga, cancelamento, formação do pelotão, caixa
do Snake, crescimento do Mario e muralha do Steve. Checagem sintática com
MinGW. Sessão gráfica, testes de desempenho e pacote final pendentes.

## Lote seguinte

- O Bowser emite um evento ao tentar capturar Zelda. Mario reage à Zelda
  indicada no evento e se aproxima para afastá-la do Bowser.
- Zelda e Sheik podem trocar temporariamente de aparência. A ficha de combate
  e a identidade de cada instância continuam as mesmas.
- Donkey Kong, Link e variantes, Samus, Evoker, Mr. Game & Watch e R.O.B.
  usam as operações de movimento, dano e desenho no overlay de interações.
- Rouge, Marth e Lucina, Slime, Magma Cube, Ghast e Cacodemon receberam
  efeitos procedurais. Os efeitos de gema, espada, divisão, choro e captura
  visual do cursor usam partículas. A bola de fogo do Ghast ainda precisa
  do rebote interativo. Slime e Magma Cube ainda precisam da fusão animada.
- Zombie Pigmen disponíveis reagem a clique ou dano em um membro, respeitando
  o limite global de interações.

A cobertura por personagem inclui implementações aproximadas. Ainda faltam
equivalência integral com a especificação, acabamento dos efeitos e validação
gráfica e de desempenho. Os testes do gerenciador cobrem a seleção da Zelda
capturada e a solicitação de disfarce.

## Rebote, divisão visual e registros inativos

O clique no projétil do Ghast o devolve ao emissor. O overlay principal
continua transparente ao mouse e a janela com máscara cobre apenas os pixels
da bola rebatível. O clique fora da bola não é interceptado por essa janela.
Slime e Magma Cube apresentam duas formas provisórias que se separam e se
reencontram (TODO_SPRITE). Espécies sem regra recebem um registro inativo.

Verificação: teste de rebote e dano no Ghast, teste de divisão e cancelamento,
540 verificações de núcleo e 484 amostras de animação. Compilação cruzada
Windows x64. Ainda falta validar a máscara e o desempenho em sessão gráfica.

## Transporte do Enderman

O Enderman se teleporta sozinho ao passar o cursor por cima. Na interação por
proximidade, leva o vizinho elegível mais próximo e preserva a distância
relativa. O teste automatizado cobre os dois gatilhos, a exclusão de um vizinho
em arraste e os limites da área útil. O Wine 10 do ambiente abortou ao abrir
também um executável de controle, impedindo a validação gráfica do DSP.

## Escala da divisão

Os fragmentos do Slime e do Magma Cube agora acompanham o tamanho da silhueta.
A distância de separação usa a mesma escala. O teste de interações verifica
o tamanho calculado para uma silhueta de 30 pixels e o cancelamento do efeito.

## Expansão de VFX

O registro inclui as novas regras da Alice, Master Hand, Mewtwo, Ghast,
intimidação, Frost, Iron Golem, Bowser, Slime, Cacodemon, Sonic, Shadow e
Sandbag. Pikachu permanece fora do registro. O carregamento e a deglutição
usam status renovados por 120 ms, para expirarem em caso de interrupção.
O Slow conserva 55% da velocidade de passeio.

Limitações desta revisão: a pose de desmaio, a animação específica de boca e
braço, as poses precisas de agarrar/soltar e a guarda do Golem precisam de
trabalho adicional. Mewtwo usa um arquivo temporário em vez de simular
teclas. A procura do navegador usa o ProgId da associação de HTTP. Firefox
e navegadores sem URL de histórico conhecida são abertos sem URL específica.
O caminho Windows exige allowDesktopActions e ainda precisa ser testado
em Windows nativo. O transporte da mão usa o canto superior direito.

## Ajustes de apresentação

A Master Hand se aproxima por cima e só segura ao chegar perto. Enquanto
carrega, a janela mostra o primeiro quadro de `exorcise` sem acionar a
animação de morte. Ao soltar, volta ao repouso. O Ghast abre a boca por troca
de textura e cospe na direção para a qual está virado: 280 px/s na horizontal,
55 px/s para cima e gravidade de 350 px/s². O rebote mantém o retorno guiado.
O suor oscila ao lado da cabeça. O Slime anda horizontalmente durante a
interação de rastro e o passeio não aplica balanço de passos.

## Cursor e Sandbag

O cursor sobre a silhueta pausa o passeio e bloqueia deslocamentos de
interação. O menu abre pelo evento de contexto do mouse. O clique esquerdo
mantém as ações do modo selecionado e o arraste. O chute do Sandbag é um
deslocamento solicitado pelo clique e pode começar com o cursor ainda sobre
ele. O movimento usa gravidade, três contatos com o chão da área útil,
rebote nas laterais e perda de velocidade a cada impacto.

## Disparos

O Ghast abre a boca no mesmo passo de simulação em que o tiro sai da região
da boca. O Cacodemon dispara sozinho, com recarga de 9,8 s, em linha reta
para o lado em que está virado. O brilho provisório permanece até obter os
quadros BAL2 do DOOM. A folha do personagem e doomSprites.jpg não contêm
esses quadros. Os dashes de Sonic e Shadow saíram do registro.

O ataque do Cacodemon usa os três quadros da quarta linha de seu spritesheet,
espelhados para a direita por padrão. A bola usa a posição da boca calculada pelo renderizador no
último quadro. O alcance termina no primeiro impacto ou na borda do monitor
de origem, calculada a partir da posição do disparo.
