# Fase 9.2.2 — Benchmark de desempenho

Use o pacote Release no desktop real, sem Xvfb ou renderização por software forçada. Feche outras instâncias do DSP. Instale Python 3 e psutil (`python -m pip install psutil`). Não são necessárias permissões administrativas.

Linux, na raiz do pacote: `python3 docs/benchmark_thor.py ./DSP --suite --seconds 60 --output resultados-922`

Windows, na pasta bin: `python docs/benchmark_thor.py DSP.exe --suite --seconds 60 --output resultados-922`

Teste prolongado: substitua `--suite --seconds 60` por `--count 8 --mode walk --seconds 7200`. Para combate use `--count 8 --mode battle --seconds 1800`; a coleta termina antecipadamente se o combate acabar (não reinicia automaticamente). Cada cenário usa pasta de dados temporária e desbloqueia Thor apenas nela. Não interaja com os personagens durante a coleta.

Arquivos por cenário: scenario.json (resumo e duração efetiva), resources.csv (CPU do daemon normalizada pelo total de CPUs lógicas e RSS), metrics.csv (blocos por instância), commands.log e daemon.log. RSS não mede VRAM nem memória exclusiva. Compare no mesmo hardware, resolução, driver, sistema e condições térmicas. O modo walk habilita movimentação autônoma, não força deslocamento contínuo. A simulação não tem semente fixa neste benchmark. Os números são taxas de chamadas e tempos de CPU/espera, não FPS apresentados nem tempos exclusivos de GPU. As sondas são aninhadas: não some seus tempos. Percentis são por bloco, não percentis globais. Sondas esporádicas podem não completar um bloco; ausência de métrica não significa custo zero. O primeiro bloco pode incluir aquecimento. Não há avaliação estética automática. A instrumentação tem custo próprio.
