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

O modo compartilhado é obrigatório no daemon Linux e Windows; a variável
DSP_SHARED_DESKTOP não seleciona mais o modo de renderização. No Windows o compositor usa o alpha da janela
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

## Transferência parcial no caminho nativo do Windows

O framebuffer do produtor conserva a resolução, a profundidade e a margem
definida pelo catálogo. Para modelos com animação importada, altura calibrada
e escala de tela de 100%, o caminho independente pode ler apenas a projeção
do corpo em repouso. A janela visível recebe a união dessa área com os
painéis de HP e SP, arredondada para fora em blocos de 64 pixels. Projeções
incompletas, outras escalas de tela, combate e sobreposições adicionais
mantêm a transferência final integral. Uma mudança de origem ou tamanho
invalida a leitura assíncrona anterior.

Na Intel HD 4600, com quatro instâncias de Thor em repouso e tela de
1440 × 900, cada produtor manteve 1028 × 1227 pixels. A janela visível
observada media 256 × 320, reduzindo em 93,5% os pixels transferidos
na etapa final. Os testes usaram o daemon padrão com DSP_PERF=1, dados
temporários, início controlado e movimento autônomo desativado.

| Mediana dos blocos em 10 segundos | 07ab9ae | Transferência parcial |
|---|---:|---:|
| independentPresent por segundo por instância | 10,24 | 27,69 |
| independentPresent, p50 | 4,807 ms | 0,349 ms |
| frameBodyRead, p50 | 4,815 ms | 1,093 ms |
| independentShape, p50 | 1,223 ms | 0,104 ms |

Na repetição final de 30 segundos, cada instância completou 752 apresentações
nos blocos registrados. As taxas individuais foram 25,102, 25,095, 25,105
e 25,111 por segundo, calculadas dividindo a contagem pela soma dos
intervalos de cada instância. A margem sobre 25 é pequena. A sonda conta
chamadas bem-sucedidas de apresentação nativa. A taxa de imagens distintas
exibidas no monitor e a taxa em combate podem diferir.

No arraste de um Thor, 150 capturas de 120 × 120 centradas no cursor após
DwmFlush contiveram entre 8.965 e 10.291 pixels diferentes do fundo.
WindowFromPoint identificou o personagem no cursor em todas as amostras.
A medição baseada apenas no canto da janela registrou uma perda de silhueta
quando o nome provocou a transição entre a janela integral e a reduzida.
O canto muda de posição nessa transição mesmo com o corpo parado.

O teste windows-native-transfer compara a imagem RGBA reconstruída com uma
leitura integral do mesmo framebuffer antes, durante e após um impacto.
Essa leitura de referência só existe no binário de testes. O teste desativa
o PBO para comparar a mesma pose. Os benchmarks usam o PBO padrão.

### Validação da versão 1e4fe3f

Os 58 testes passaram no Windows. Uma reinicialização interrompeu o CTest
durante roster-rendering, após os testes 1 a 19. Os testes 21 a 58 foram
executados separadamente. Para o teste 20, 14 execuções com DSP_ROSTER_FILTER
cobriram os 266 identificadores do catálogo, em 13 lotes de 20 e um de 6.
A comparação dos registros PASS com os arquivos de catalog/characters
confirmou uma aprovação por identificador, sem ausências ou duplicatas.

O SHA-256 de staging/bin/DSP.exe coincidiu com o de build-windows/DSP.exe
e foi `84B1C0013D0BD61B2351679A618D1839A8AE77E7933E36862C622425933C6DC1`.

## Oito personagens e batalha 4 contra 4 no Windows

Em `b79cb30`, a composição de painéis opacos reutiliza os pixels do modelo
já lidos para colisão. Isso evita enviar o painel à GPU e ler o quadro
novamente. A transferência recortada inclui as áreas de equipe, turno,
movimento, dano e efeitos. Efeitos translúcidos mantêm a composição na GPU.
Quando a escala ou a projeção impede um recorte seguro, o caminho completo
continua disponível.

Medição com o portátil Release, i7-4770, Intel HD Graphics 4600, escala de
100% e oito instâncias de Thor em janelas nativas independentes. Com
`DSP_BENCHMARK_CONTROLLED=1` e `DSP_BENCHMARK_ALLOW_OVERLAP=1`, a caminhada
automática ficou desligada e houve sobreposição em repouso. O aquecimento
foi de cinco segundos após a invocação e quatro após iniciar a batalha.

Cada faixa mostra a menor e a maior média por personagem de apresentações
nativas bem-sucedidas por segundo. A média divide o total de amostras
pela duração acumulada dos blocos de `independentPresent`. Blocos de 16
amostras podem cruzar os limites do intervalo. A medição não distingue
quadros únicos exibidos pelo compositor do Windows.

| Versão e duração por cenário | Repouso | Batalha 4 contra 4 |
| --- | ---: | ---: |
| `5d2b75c`, 20 s | 20,86–20,87 | ≈ 7,00 |
| `b79cb30`, 20 s | 38,35–38,71 | 37,05–37,38 |
| `b79cb30`, 60 s | 34,95–35,28 | 31,75–32,15 |

A primeira tentativa longa expirou na consulta inicial `list-active`.
Na repetição, a segunda consulta funcionou antes da coleta. Os oito
personagens continuaram ativos até o fim, com a batalha na ação 14.

Na referência, o caminho de `DSP_PERF_FILE` já foi fornecido com barras
normalizadas para evitar penalizar a versão antiga. O ajuste `9d0682d`
normaliza o caminho internamente e evita reabrir o arquivo de diagnóstico
em cada registro. Ele só afeta execuções com esse diagnóstico habilitado.

O teste de transferência nativa ampliado compara os pixels RGBA com o
framebuffer completo em etapas de batalha. Passaram 57 testes mais
`roster-rendering` em 14 lotes, com 266 identificadores únicos conferidos
contra o catálogo. No arraste de um Thor, as 150 capturas de 120 × 120
ao redor do cursor em 4,15 s continham a silhueta esperada. Essa amostragem
não cobre todos os intervalos entre capturas nem todos os modelos em arraste.
A verificação auxiliar pelo canto da janela registrou uma falha, sem perda
da silhueta ou do alvo sob o cursor.

SHA-256 do portátil e do binário compilado em `b79cb30` —
`5EDB688FA687EF32957D7956F661FBA689FC1462C8BE79C35B8AF4867F6CB80A`.
