# Fase 9.2.2 — Benchmark de desempenho

Use o pacote Release no desktop real, sem Xvfb ou renderização por software forçada. Feche outras instâncias do DSP. Instale Python 3 e psutil (`python -m pip install psutil`). Não são necessárias permissões administrativas.

Linux, na raiz do pacote: `python3 docs/benchmark_thor.py ./DSP --suite --seconds 60 --output resultados-922`

Windows, na pasta bin: `python docs/benchmark_thor.py DSP.exe --suite --seconds 60 --output resultados-922`

Teste prolongado: substitua `--suite --seconds 60` por `--count 8 --mode walk --seconds 7200`. Para combate use `--count 8 --mode battle --seconds 1800`; a coleta termina antecipadamente se o combate acabar (não reinicia automaticamente). Cada cenário usa pasta de dados temporária e desbloqueia Thor apenas nela. Não interaja com os personagens durante a coleta.

Arquivos por cenário: scenario.json (resumo e duração efetiva), resources.csv (CPU do daemon normalizada pelo total de CPUs lógicas e RSS), metrics.csv (blocos por instância), commands.log e daemon.log. RSS não mede VRAM nem memória exclusiva. Compare no mesmo hardware, resolução, driver, sistema e condições térmicas. O modo walk habilita movimentação autônoma, não força deslocamento contínuo. A simulação não tem semente fixa neste benchmark. Os números são taxas de chamadas e tempos de CPU/espera, não FPS apresentados nem tempos exclusivos de GPU. As sondas são aninhadas: não some seus tempos. Percentis são por bloco, não percentis globais. Sondas esporádicas podem não completar um bloco; ausência de métrica não significa custo zero. O primeiro bloco pode incluir aquecimento. Não há avaliação estética automática. A instrumentação tem custo próprio.

## WIN-02.5d (Windows experimental)
Ative somente com `DSP_WINDOWS_LAYERED_INDEPENDENT=1`. O QWidget permanece logicamente visível para o Service e inicializa o contexto Qt; após o primeiro quadro nativo seu recorte fica vazio e seus updates automáticos são desativados. O timer usa o mesmo contexto em QOffscreenSurface, FBO RGBA8 próprio e QOpenGLPaintDevice. A janela nativa apresenta BGRA premultiplicado; o fallback restaura updates e máscara Qt. `independentRead` e `independentPresent` medem leitura e apresentações bem-sucedidas por instância, não FPS observados no monitor. O benchmark idle exige amostras de ambas as sondas para todos os personagens. Validação visual em Windows real ainda obrigatória: invocação, sprites e modelos, HUD, hover, clique, arraste, duplo clique, menu, sobreposição, DPI, ocultação e exorcismo.

O teste `windows-independent-rendering` verifica conversão de pixels, encaminhamento de clique e duplo clique, reapresentação depois de mover/ocultar/mostrar e produção de frames com updates Qt desativados. O benchmark também rejeita fallback registrado no daemon.log. A aparência e o roteamento real entre processos ainda exigem verificação manual.

## WIN-02.8 — diagnóstico de custo e I/O de métricas (Windows)

Com as três opções WIN-02.7, execute dois cenários idle de oito Thors por 90 s, no mesmo executável Release, com `DSP_PERF_KEEP_OPEN` ausente e depois igual a 1. O segundo mantém o arquivo de métricas aberto por thread, mas faz flush de cada bloco para preservar a leitura durante o benchmark. Nenhuma opção muda a qualidade gráfica. Sem a variável, permanece o caminho anterior; Linux não usa a nova opção. Compare taxas de apresentação, máximos dos intervalos, CPU e RSS. Repetir A/B se a diferença for pequena; não confundir taxa de chamadas com FPS do monitor.

Novas sondas de 120 amostras: independentFrame (frame nativo completo bem-sucedido, inclui custo de sondas internas), independentContext (makeCurrent), independentSetup (preparação OpenGL/FBO), independentRelease (release/doneCurrent), independentShape (região alfa). Não somar sondas aninhadas nem comparar diretamente p99 de blocos de 16 com os de 120. O benchmark deve ter oito instâncias de cada sonda nova, zero fallback e encerramento normal. A comparação A/B inclui a mesma instrumentação nos dois casos.

## WIN-02.9 — leitura PBO experimental

Com a configuração B da WIN-02.8 (incluindo `DSP_PERF_KEEP_OPEN=1`), compare `DSP_WINDOWS_INDEPENDENT_PBO` ausente e igual a 1. A opção só vale para a apresentação nativa Windows, em idle estável; o último buffer concluído pode representar o quadro anterior. A região alfa e o corpo de entrada acompanham os pixels apresentados. Mudanças de estado, batalha, efeitos, hover, arraste, resize e ocultação invalidam ou evitam a fila; a leitura síncrona permanece para bootstrap e fence atrasada. Erro GL causa fallback nativo existente e invalida a execução. Não habilitar por padrão antes da validação real.

`independentPboConsume` mede consumo bem-sucedido de uma transferência anterior; `independentPboSync` mede leituras síncronas da opção experimental. Exija oito instâncias de consumo no benchmark idle, além das sondas anteriores, sem fallback. Execute o teste windows-independent-rendering também com a opção ligada: ele exige consumo efetivo para sprite e modelo, e mantém as verificações de HUD, entrada e ocultação. Em condições normais mantenha DSP_PERF desligado; os ganhos do logger não são ganhos garantidos de produção.

## WIN-06 — encerramento após batalha

O relatório de 2 contra 2 registrou vitória e resposta positiva a quit, mas o lock permaneceu após 15 s. DesktopArena rejeita eventos de fechamento comuns; a saída explícita no Windows libera a arena e chama exit(0) após salvar e responder ao cliente. O fechamento comum continua protegido. O teste windows-quit-with-arena exige que o comando quit encerre o event loop apesar de uma arena visível que rejeita close(). O teste não substitui o benchmark de processo real: repetir apenas battle-4 e battle-8, verificar resultado ou duração, ausência de fallback, saída do processo e remoção do lock. Os logs DSP_SHUTDOWN delimitam o encerramento para diagnóstico. Linux mantém o caminho anterior.

### WIN-06 — preparação determinística do benchmark

No Windows, `DSP_BENCHMARK_CONTROLLED=1` suprime exclusivamente a invocação automática inicial e os encontros aleatórios/Herobrine no processo de teste. Não modifica a configuração normal nem impede comandos explícitos. Use um diretório de dados isolado, restore=false e valide initial_active_count=0. O teste windows-controlled-start confirma inicialização vazia, saída e remoção do lock. O benchmark registra a opção e falha se houver personagem inicial. Para cenários de carga com pouco espaço físico, `DSP_BENCHMARK_ALLOW_OVERLAP=1` usa o suporte de sobreposição existente, mantendo limites de tela e de instâncias. Registre a opção separadamente; esse modo não valida posicionamento sem sobreposição. Uma tela que não comporta nem um Thor ainda deve produzir erro. A configuração padrão de produção e o comportamento Linux permanecem inalterados.

## Finalização Windows — configuração de produção

WIN-07 aprovada: 300 s, oito Thors, 14,77 apresentações/s por personagem, CPU 7,72%, pico RSS 563,57 MiB, diferença de medianas entre o primeiro e o último minuto -0,57 MiB, zero fallback e encerramento correto. A variação de desempenho entre execuções permanece uma limitação conhecida; cinco minutos não provam ausência de vazamentos. O daemon Windows agora aplica automaticamente renderização independente, PBO ocioso, HUD raster e relógio central. O gravador persistente só atua quando DSP_PERF=1; a instrumentação continua desligada por padrão. Cada opção pode ser desativada explicitamente com valor 0, inclusive o renderizador independente para diagnóstico. O modo controlado e a permissão de sobreposição permanecem exclusivos de benchmarks explicitamente configurados. Não há mudança de defaults no Linux nem nos modos de captura. O teste windows-production-defaults verifica os cinco valores, os opt-outs e os renderizadores nativos 2D/3D. Validar o pacote portátil com PATH do sistema e sem flags de renderização, além da inspeção visual manual em modo normal. Não é necessário repetir todas as rodadas de desempenho.

## Fase 9.2.7 — efeitos e partículas (base portátil Windows)

Porta as melhorias do PR #12 à versão consolidada WIN-07 sem sobrescrever as correções de encerramento, inicialização ou renderização. Metadados de VFX pré-decodificados, cache de imagens de 32 MiB preservado, snapshots expirados e cancelados liberados. Regressões de seleção de frames e vida útil em interactions. Compilação Release e testes locais com UCRT64, sem dependência de GitHub Actions; inspeção visual dos efeitos ainda necessária. Não altera o pacote portátil anterior. As demais mudanças da linha main não estão automaticamente integradas.
