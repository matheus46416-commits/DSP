# DSP 0.4 para Windows x64

Extraia o ZIP inteiro em pasta nova e abra DSP.exe. Antes de atualizar, encerre a
versão anterior com quit ou pelo menu do personagem. DLLs/plugins/assets devem
permanecer juntos. Requer Windows 10/11 x64 com OpenGL 3.3, sem instalação administrativa.

No prompt, `summon JackFrost 2`. Comece o arraste com o botão esquerdo no
peito do personagem, em qualquer modo. Uma ação de clique não acontece durante o arraste.
Botão direito abre opções. Perguntas (`ask`) apenas abrem pesquisa no navegador.
Não há modelo, provedor, cliente HTTP de perguntas ou chave de API.

## Atualização das animações e da batalha

Jack Frost usa uma trajetória externa para manter as luvas livres da cabeça,
do gorro e da roupa. No ataque, ele recua antes de avançar num tapa de mão
aberta. Na vitória, dá dois pulos curtos com os braços abertos. Em batalha automática, os participantes ficam em três quartos. O atacante
vira para o alvo escolhido, e o arraste atualiza a direção durante a luta.
O arraste usa a tela inteira de cada monitor. A margem transparente da janela
pode ultrapassar as bordas para que o personagem chegue aos cantos.

Para reconstruir a animação a partir da cena editável com Blender 4.3 ou mais recente:

```sh
blender -b -t 2 --python-exit-code 1 --python tools/create_animations.py -- animations/JackFrost.blend
python tools/validate_assets.py
python tools/validate_motion.py
```

## Thor e Jack Frost

Todos os demônios usam o selo durante a invocação. O Thor tem quatro clipes
originais. Na guarda, Thor gira o quadril, dobra os dois cotovelos e mantém
o punho esquerdo perto do joelho direito. A perna direita fica na frente e
a esquerda se estende para trás. O martelo fica abaixo do rosto na guarda.
No ataque, o giro do quadril conduz a martelada. Na vitória, Thor vira de
frente enquanto baixa o martelo e ergue o punho esquerdo. Depois, volta à
guarda. O catálogo define Thor como o maior personagem e reduz a escala de
Jack Frost.

Consulte `info ESPÉCIE` para ver atributos, afinidades e habilidades.
Use `battle-team ID ID ID ID vs ID ID ID ID` para iniciar a batalha automática.
Cada time pode ter de um a quatro membros. `battle ID ID auto` inicia um
combate automático de um contra um. `battle status` informa o ator, os
ícones inteiros e piscando e o resultado. `battle stop` encerra a batalha.

O impacto ocorre após o clipe de ataque. O dano aparece em vermelho e uma
esquiva mostra `MISS` em cinza. Efeitos em área entram na fila de apresentação.
Os rótulos `TEAM 1` e `TEAM 2` aparecem em vermelho e azul, e o nome do
movimento aparece acima de quem o usa. Os derrotados saem com exorcismo e os sobreviventes vencedores comemoram
quando há um clipe disponível. O HUD exibe como SP os mesmos pontos que o
catálogo usa como MP.

As fórmulas numéricas do DSP usam o catálogo fornecido e coeficientes próprios.
Em golpes mistos, a ordem é absorção/reflexão, erro/nulidade, bônus, normal.
O limite de 400 ações encerra confrontos sem vencedor como empate.

Para regenerar os quadros do Thor:

```sh
blender -b -t 2 --python-exit-code 1 --python tools/create_thor_motion.py
```

## Modelos estáticos e mensagens

Use `list` para consultar o catálogo e invoque os novos modelos com `summon ID`.
Os personagens podem ser arrastados, participar de batalhas e ser removidos
com `exorcise ID`. A moto do Hell Biker recebeu
pneus e aros novos montados nos cubos do arquivo fornecido.

O DSP mantém as respostas no prompt. As mensagens de eventos automáticos e
temporizadores ficam no arquivo `daemon.log`, na pasta de dados do DSP.

## Verificação da versão anterior

- Compilação cruzada MinGW GCC 14 x64, Qt 6.8.2, Assimp 5.4.3 e GLM.
- 42 verificações do núcleo passaram, incluindo migração de configurações obsoletas.
- 50 verificações desktop passaram em Linux e no EXE Windows pelo Wine: duas janelas, sete modos de arraste,
  posições independentes, limiar clique/arraste e limites do monitor.
- Handler de URLs comprova `ask`/`search` com termos e acentos preservados, sem rede.
- 484 amostras de animação; 73 chamadas PE de integração e dez capturas OpenGL.
- 14 arrastes adicionais via Win32 SendInput, em duas instâncias nos sete modos,
  confirmados pelas posições reais das janelas e pelo gerenciador.
- 89 chamadas CLI e dez capturas também passaram no Linux X11.
- Os binários PE são executados através do Wine 10.0 com qwindows/Mesa/X11.
- **Não houve teste em Windows nativo**, GPU física ou mão humana operando o mouse. SendInput exercitou o fluxo nativo de
  eventos Windows através do Wine, em vez de chamar somente os handlers Qt.

`Verificacao-Windows.zip` contém resultados e logs atualizados. `runtime-manifest-windows.json`
lista imports PE e hashes das DLLs. Qt Network é usado para named pipes locais e
permanece uma dependência de IPC, sem clientes de IA no código do aplicativo.

## Recompilar

Use `portable/build_windows.ps1` em Windows com dependências Qt/Assimp/GLM do mesmo
compilador x64, ou `portable/mingw-toolchain.cmake` em Linux. O empacotador
`portable/package_windows.py` fecha os imports de DLLs e copia os recursos necessários.
O autoextrator legado do Jack Frost não é o launcher do DSP.

## Animações anteriores (0.4)

Hurt abaixa a cabeça e avança as duas mãos e os dois pés. Attack usa a mão esquerda
para um tapa à altura da cabeça, acompanhada pelo corpo. Victory ergue a direita
na diagonal, salta cerca de 18 cm e gira 360 graus na descida. Exorcise inclui todo
o selo na máscara visual e preserva suas laterais.

180 frames foram renderizados pelo PE Windows via Wine e 180 em Linux, sem cortes
no viewport. A imagem real da janela mostrou todos os 10.322 pixels selecionados
do selo. O teste desktop também confere que a máscara inclui a área completa do efeito.
Não é um teste em Windows nativo; foi usado Wine 10.0 com qwindows e Mesa/X11.
