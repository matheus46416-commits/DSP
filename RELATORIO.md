# DSP 0.4 — movimentos do Jack Frost e selo completo

## Novas animações e correção do selo

- Machucado: cabeça baixa cerca de 11 cm; ambas as mãos e ambos os pés avançam.
- Ataque: mão esquerda levantada, seguida por tapa à altura da cabeça, com torso,
  quadril e pernas participando. A preparação foi ajustada para deixar a mão visível.
- Vitória: mão direita para cima e para fora, pequeno salto de 18 cm e giro de
  360 graus somente durante a descida. Braços e pernas retornam ao neutro.
- Exorcismo: máscara atualizada ao entrar no estado; área completa do selo incluída
  e desenho com margem lateral. A silhueta de idle deixa de recortar o efeito.
- Idle, DAE, texturas, frames originais do selo, arraste em todos os modos e pesquisa
  somente pelo navegador foram preservados. Nenhuma integração de IA foi adicionada.

Verificações: GLB/JSON, direções e alturas das juntas, giro completo, pés acima do
piso, 180 frames renderizados em Linux e 180 no PE Windows pelo Wine, todos dentro
 da janela. Capturas reais da área de trabalho confirmam 100% dos 10.322 pixels azuis
selecionados do selo, incluindo as bordas. Testes desktop passaram com 50 verificações
em cada plataforma, e a integração Windows passou com 73 chamadas e dez capturas.
Os números de chamadas podem variar conforme os polls de batalha.

## Funcionalidades preservadas da versão anterior

1. Todos os personagens são arrastáveis com o botão esquerdo, independentemente do
   modo (normal, hit, exorcise, celebrate, command, battle ou move).
2. O limiar de arraste do Qt distingue clique e movimento. Ações e menus só são
   disparados após soltar sem arrastar. Arraste não ataca, exorciza nem abre menus.
3. Posições são notificadas ao gerenciador para persistência; outra instância não
   se move junto. Automação procedural pausa enquanto a janela é arrastada.
4. Integrações com modelos locais/externos foram removidas, incluindo clientes HTTP,
   configurações, leitura de chaves e callbacks de resposta. O teste antigo dessas
   integrações foi removido, assim como plugins TLS e bibliotecas extras do pacote.
5. `ask` e `search` fazem somente QDesktopServices::openUrl para uma pesquisa no
   navegador padrão. Não há geração de resposta no programa.
6. Configurações obsoletas são descartadas na carga e removidas do arquivo no startup,
   sem perder os campos atuais. Combate automático repete ataque físico; não há
   seleção estratégica de habilidades.

## Mantido

Modelo/PNG/selo originais, idle, ações Blender, instâncias independentes, animações,
batalhas manuais, movimento por coordenadas, catálogo, favoritos, lembretes, timers,
notas e persistência opcional. Não há autostart, serviço nem pedido de administrador.

## Verificação

O pacote é compilado para Windows x64 com MinGW GCC 14 e Qt 6.8.2. As verificações
atuais incluem núcleo, amostragem de animação e um novo executável desktop que abre
duas janelas e envia eventos Qt de mouse em todos os modos. Perguntas são verificadas
com um handler de URLs do Qt, sem visitar sites externos.

Resultados: 42 verificações de núcleo, 484 amostras de animação, 50 verificações
desktop em cada plataforma, 73 chamadas
PE de integração Windows/Wine; os testes anteriores de arraste livre continuam cobertos.

Os logs e resultados desta versão acompanham `Verificacao-Windows.zip`. A integração
executa os EXEs através do Wine 10.0 com o plugin qwindows e Mesa/OpenGL por software;
isso não equivale a validação em Windows 10/11 nativo. O source também é compilado e
testado em Linux X11. Resultados exatos estão no documento `docs/WINDOWS.md` e nos logs.

## Executar/atualizar

Encerre a versão antiga com `quit` ou pelo menu Encerrar DSP. Extraia todo o novo ZIP
em pasta nova, execute `DSP.exe` e digite `summon JackFrost 2`.
Arraste qualquer personagem; não precisa selecionar modo mover.
`ask SUA PERGUNTA` apenas abre uma pesquisa no navegador padrão.

## Limitações

Windows nativo/GPU física ainda não testados. A máscara de input é aproximada, herdada
do original. Áudio e atalhos globais permanecem ausentes. GLB é asset editável;
o runtime usa DAE + keyframes JSON para preservar o idle. Temporizadores dependem
do processo ativo. Catálogo está preparado para expansão, mas não inventa modelos.

## Arquivos principais alterados

`src/OverlayWidget.*`, `src/Service.*`, `src/Core.cpp`, `CMakeLists.txt`,
`tests/desktop_tests.cpp`, `tests/core_tests.cpp`, scripts de empacotamento e documentação.
A lista comparada com o ZIP original está em `docs/ARQUIVOS.md`.

## Level up e empate

Vitórias evoluem as instâncias sobreviventes. O ganho é aplicado antes da
apresentação e o snapshot grava levelsGained. A derrota zera a progressão.
O nível 99 limita o bônus efetivo. Assim, a ficha de Metatron com nível
base 95 comporta quatro ganhos, enquanto o exemplo com g = 10 representa
o cálculo antes da aplicação desse limite.

Empates retiram os combatentes e exibem uma mensagem após as derrotas.

### Validação desta atualização

O build Linux usa Qt 6.8.2. O ambiente desta entrega não disponibiliza
um servidor X11 funcional para a validação interativa. A toolchain
Windows encontrada inclui MinGW GCC 14 e Qt 6.12.0, incompatível com
a versão 6.8.2 solicitada. Não houve validação em Windows nativo nem
pelo Wine desta atualização. O histórico acima se refere à versão antiga.

## Integração do Boneco de Neve

O DSP carrega o GLB fornecido pelo projeto Electron com Assimp. Como o GLB
não contém clipes, as poses foram traduzidas para transformações procedurais
do overlay. Passeio, arraste, invocação e batalha usam as instâncias do DSP.
O catálogo inclui Bufu, Mabufu, Dia e Rakukaja. No Windows e no Linux X11, a interação
desenha neve junto à borda inferior da área útil e habilita o Manto de Neve
ao iniciar combate com um boneco disponível. Veja o guia para os gatilhos.

Verificação desta edição: suíte de núcleo em Linux e compilação cruzada para
Windows x64. A validação gráfica em Windows permanece pendente.

## Interações selecionadas

A execução e o painel ficam limitados a Boneco de Neve, Pixie, High Pixie,
Creeper e Enderman. O teleporte do Enderman dispensa o cursor e usa o
intervalo de recarga existente. O Manto de Neve vale para cada time que
começa a batalha com um Boneco de Neve.
