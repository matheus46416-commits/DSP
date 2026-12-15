# Apresentação compartilhada no Windows

Em 15/12/2026, o teste Release no i7-4770 com 8 GB usou Intel HD Graphics
4600, OpenGL 3.3.0 Build 20.19.15.4835 e swap interval 1. O framebuffer de
desenho tinha 24 bits de profundidade. O diagnóstico de 0 bits durante
initializeGL antecede a criação desse framebuffer.

Com o UCRT64 no PATH, execute em PowerShell na raiz do repositório.

```powershell
$env:DSP_PERF='1'
$env:QT_FORCE_STDERR_LOGGING='1'
& build-windows/dsp-rendering-smoke-tests.exe --shared-frames
```

O teste usa um produtor de model.DAE, aquece por dois segundos e conta
mudanças da imagem concluída durante cinco segundos. A superfície recebe
cada nova imagem imediatamente. O Service real sincroniza em outro relógio.
A fase de arraste é posterior à contagem e inclui captura, inversão de
direção, mudança do tamanho do canvas e amostragem do alpha na composição Qt.

| Medição | 2962588 com a sonda | Após alterações |
|---|---:|---:|
| Imagens concluídas | 125 | 125 |
| FPS do produtor | 25,00 | 25,00 |
| Silhuetas vazias | 0 | 0 |
| Maior intervalo entre imagens | 44 ms | 48 ms |
| qtUpdateRequest | 3,95 ms | 3,77 ms |
| qtComposeToSwap | 1,76 ms | 1,62 ms |

Os tempos são medianas dos p50 dos sete últimos blocos de 16 amostras
da janela de medição. As sondas são aninhadas. Uma rodada por versão
não permite atribuir a variação exclusivamente à mudança de código.

O modo compartilhado continua experimental e exige DSP_SHARED_DESKTOP=1
no processo do daemon. No Windows o compositor usa o alpha da janela
em camadas para a passagem de cliques. O teste não mede apresentações do
DWM nem verifica cliques entre processos. A remoção dos produtores exige
comparar múltiplos personagens e exercitar os ciclos de vida dos contextos.

## Medição do portátil com o serviço completo

No desktop de 1440 × 900, o daemon executou com dados temporários,
DSP_BENCHMARK_CONTROLLED=1, DSP_BENCHMARK_ALLOW_OVERLAP=1, DSP_PERF=1,
movimento autônomo desligado e uma ou quatro instâncias de Thor. Cada janela
de personagem media 1028 × 1227. Após cinco segundos de aquecimento, a coleta
usou sete segundos de blocos de desempenho. As taxas são medianas dos blocos
das instâncias. Os tempos são medianas dos p50 de cada bloco.

| Cenário e sonda | 4868f03 | Com atualização nativa do arraste e varredura otimizada |
|---|---:|---:|
| 1 nativo, independentPresent por segundo | 37,57 | 37,45 |
| 1 nativo, overlayPass | 7,03 ms | 4,97 ms |
| 4 nativos, independentPresent por segundo por instância | 12,54 | 13,44 |
| 4 nativos, overlayPass | 8,94 ms | 7,29 ms |
| 4 compartilhados, qtFrameSwapped por segundo por produtor | 11,10 | 12,12 |

O teste de arraste moveu um único Thor em uma trajetória de ida e volta
com mensagens dirigidas à janela nativa. A cada uma das 150 posições,
a sonda aguardou DwmFlush e consultou GetWindowRect e WindowFromPoint.
A janela ultrapassou 3 px de desvio horizontal em 127 amostras antes e uma
depois. A frequência de mudanças de posição foi de 34,22 e 50,38 por segundo.
Havia uma compilação em curso na primeira rodada. Em ambas as execuções,
ao menos um ponto da silhueta continuou atingível em todas as amostras
e o canto transparente deixou passar o teste de entrada antes do arraste.

O movimento da janela pode reutilizar a imagem completa anterior. A frequência
de mudanças de posição não mede a frequência de poses novas. WindowFromPoint
avalia a seleção da janela pelo sistema. A amostragem não captura pixels do
monitor nem comprova ausência de cintilação entre amostras.

Uma rodada adicional com o portátil atualizado usou fundo uniforme e captura
de 120 × 120 pixels do desktop por BitBlt com CAPTUREBLT após DwmFlush.
A área acompanhou a janela durante 150 amostras em 4,87 segundos. Entre
9.399 e 10.465 pixels diferiram do fundo em cada amostra, sem recorte vazio.
Com a coleta ativa, a janela mudou de posição 29,33 vezes por segundo e
independentPresent registrou 37,22 chamadas por segundo. O resultado cobre
um Thor em arraste no Windows, sem garantia sobre intervalos não amostrados.

A suíte Release do Windows passou em 57 de 57 testes (3.726,99 segundos).
O teste roster-rendering registrou 266 de 266 personagens. Não houve
execução em Linux nesta rodada.
