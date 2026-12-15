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
