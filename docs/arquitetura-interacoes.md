# Arquitetura de interações do DSP

A fase 1 introduz regras tipadas em C++20. `InteractionRule` declara espécie,
gatilho, recarga, alcance retangular e uma sequência de behaviors. `composeRule`
usa o ciclo de vida de `ImmediateInteraction`, preservando a ordem dos alvos e
das operações. O motor continua responsável por disponibilidade, cancelamento e
recarga. Efeitos de jogo são emitidos por `InteractionContext::applyEffect`.
Partículas seguem pela fila já existente do motor.

Os behaviors iniciais são cura fixa, efeito temporário, emissão de partículas
e deslocamento por atração ou repulsão. Pixie e High Pixie compartilham a mesma
regra com valores de cura diferentes. A escolha retangular dos alvos e o
gatilho anterior foram preservados. O catálogo e os snapshots usam o formato
já existente.

A política de queda distingue bloqueios de locomoção, como o cursor sobre
o personagem, de estados que assumem o controle da posição, como batalha,
relatório e quique do Sandbag. Um personagem terrestre solto no ar volta a
cair quando esses estados terminam. A posição horizontal da soltura é preservada.

## Sequência de refatoração

1. Migrar um grupo pequeno de interações simples por vez. Comparar o traço
   de efeitos, a seleção de alvos, as partículas e a recarga com a versão anterior.
2. Extrair o despacho de efeitos de `Service.cpp`, preservando ordem, guardas
   e notificações. Levar a aplicação dos efeitos de combate para o mesmo
   mecanismo somente depois de testar as diferenças entre combate e desktop.
3. Fixar traços determinísticos para Creeper, Enderman, Ghast e Master Hand,
   incluindo interrupção, remoção de alvo, reinício e fim de batalha.
4. Extrair módulos coesos de movimento, combate, persistência e renderização
   dos arquivos centrais. Manter classes dedicadas para interações que exigem
   máquinas de estado próprias.
5. Avaliar regras externas versionadas após estabilizar o vocabulário de
   behaviors. A fase inicial não altera o esquema do catálogo.

## Fase 2 — lote incremental

Migrados Angel Choir, Ofanim, Ghosts e Snowman. Somente Snowman está
registrado no Service desta versão do ZIP; os outros três já existiam como
implementações não registradas e continuam assim para não alterar o runtime.
Pixie e High Pixie conservam os defaults anteriores. O compositor aceita
alcance vertical independente, inclusão do ator, exclusão de alvos arrastados
e uma sequência de behaviors executada após todos os alvos. Foram adicionados
HorizontalPushBehavior, ActorBurstBehavior, CursorTrailBehavior e
WorkAreaSnowBehavior. A ordem das chamadas aleatórias foi mantida na forma
original (a ordem de avaliação dos argumentos depende do compilador C++).

O teste CTest `rule-migration` compara as implementações originais congeladas
com as novas, incluindo efeitos, partículas, chamadas RNG, eventos e recarga.
Não foi possível compilar neste ambiente: Qt6Config.cmake ausente e repositórios
APT inacessíveis. Portanto a equivalência ainda precisa ser confirmada por
execução. Nenhuma alteração no catálogo, snapshots ou registro do Service.
Próximo lote: migrar Frost com seleção de alvo mais próximo; depois centralizar
o despacho de efeitos e ampliar os testes das quatro interações críticas.

## Fase 3 — família Frost

A Fase 2 foi validada pelo GitHub Actions (5/5 conjuntos CTest aprovados).
JackFrost, JackFrost2D e BlackFrost agora usam InteractionRule, com seleção
opcional NearestTarget por distância Manhattan estritamente menor que 100.
Empates preservam a ordem do contexto; alvos arrastados e indisponíveis são
excluídos. Os gatilhos retangulares originais permanecem independentes da
seleção. StatusBehavior aplica Freeze; IceMarkerBehavior e ActorSnowBehavior
preservam a posição alternativa no cursor, sprites, cores, intensidade e RNG.
Recarga de 8500 ms e registro no Service permanecem inalterados.

O teste rule-migration mantém a referência congelada da Fase 2 e compara as
três espécies, empates, fronteiras, ausência de alvo, intensidade e gatilhos.
A comparação agora inclui metadados dos sprites e atores dos eventos, além
de uma verificação direta de efeito e contagem de partículas.
Não foi possível configurar CMake localmente por ausência de Qt6Config.cmake;
validar novamente os cinco conjuntos CTest no GitHub Actions antes de avançar.
As demais interações antigas continuam intactas. Próximo passo: centralizar
o despacho de efeitos, mantendo os testes e o comportamento existentes.

## Fase 4 — despacho de efeitos desktop

O callback de `Service.cpp` delega a `Service::dispatchInteractionEffect`,
implementado em `src/EffectDispatcher.cpp`. A extração mantém os mesmos dados
privados do serviço, sem criar um segundo estado ou alterar o catálogo.
A ação específica do sistema operacional permanece em `Service::applyDesktopIllusion`;
o registro de mensagens é fornecido pelo serviço. A ordem das guardas, efeitos,
publicações e alterações de `dirty` permanece a mesma. Combate e desktop ainda
não compartilham o despacho; a unificação fica para uma etapa posterior.

O teste CTest `effect-dispatch` chama o despacho real sem iniciar o daemon,
com relógio e aleatoriedade controlados. Cobre guardas, defesa, cura, limites,
renovação de status, imunidade, soltura, deslocamento e registro de morte e
revive. Não cobre diretamente janelas, notificações enfileiradas ou ações do SO.
A compilação e execução dependem da CI com Qt6; a configuração local não
foi possível por falta de Qt6.

## Fase 5 — traços críticos

Novo alvo CTest `critical-interactions`: exercita o InteractionManager real com
relógio por passos explícitos e RNG fixo. Cobre cancelamento por batalha,
reinício após recarga, remoção de ator/alvo, emissão de efeitos e limpeza de
partículas/projéteis. Nenhuma lógica de produção foi alterada. A expiração real
de Carried no Service e a integração com a batalha ainda exigem testes próprios.
A execução depende da CI com Qt6; não validada localmente.

## Fase 6 — primeira extração de módulos centrais

Movidos sem alterar os corpos das funções: locomoção e Crash para
`ServiceMovement.cpp`, salvamento para `ServicePersistence.cpp`, apresentação
pós-batalha, HUD e posicionamento de equipes para `ServiceBattlePresentation.cpp`,
e entrada do mouse e geometria para `OverlayInput.cpp`. Constantes de geometria
compartilhadas em `OverlayGeometry.h`. Todos os alvos CMake que compilavam os
arquivos originais receberam os novos módulos. O estado permanece nas classes
originais; não é ainda uma separação completa de responsabilidades.

`module-boundaries` verifica persistência, exclusão do chefe temporário, esquema
legado, bloqueio de movimento, expiração de relatório e geometria. A compilação
local não foi possível por ausência de Qt6; validação via CI pendente. Renderização
GL, carregamento de snapshots, motor de combate e coordenação do tick permanecem
para extrações incrementais posteriores. Nenhuma regra externa introduzida.

## Fase 6.2 — renderização e restauração

A Fase 6 inicial passou 8/8 conjuntos na CI. Nesta entrega, inicialização GL,
resize, projeção de âncoras, pintura, texto, shaders e destruição de recursos
foram movidos para OverlayRendering.cpp sem alterar seus corpos. O predicado
compartilhado de movimento fica em OverlayMotionTraits.h. Importação de modelos
e avaliação de poses permanecem no OverlayWidget.cpp. A restauração de snapshots
foi extraída de Service::start para ServicePersistence.cpp, mantendo filtros,
ordem de inicialização e propagação de erros. Novos testes persistence-restore
(round trip, filtros, alias legado, falha atômica) e rendering-smoke (framebuffer
2D e 3D). Qt6 indisponível localmente; compilação e testes pendentes na CI.
Coordenação de combate, tick e desacoplamento permanecem para a próxima entrega.

## Fase 6.3 — coordenação da simulação

A Fase 6.2 passou 10/10 conjuntos na CI. O ciclo Service::tick foi dividido
em sete etapas nomeadas, preservando a ordem original. ServiceCombat.cpp
contém início, avanço, apresentação e agendamento de batalha;
ServiceSimulation.cpp contém avanço de instâncias, recuperação e lembretes.
A interação desktop permanece em Service.cpp, em método próprio, para manter
as classes locais de overlay e entrada. O logger e a lista de chefes são
compartilhados como membros estáticos privados, sem duplicação. O estado
continua no Service; desacoplamento por interfaces fica para próxima etapa.
O teste simulation-coordination verifica pausa, avanço, recuperação, bloqueio
em batalha, temporização de turnos e lembretes. A reconstrução textual do tick
original e a comparação de startBattle confirmaram preservação dos corpos.
Configuração local bloqueada por ausência de Qt6; CI pendente.

## Fase 6.4 — fronteiras de simulação

Fase 6.3 aprovada 11/11 na CI. SimulationPolicies separa recuperação,
expiração de lembretes e temporização de turnos do Service, usando portas
estreitas de consulta/notificação e relógio injetável. A ordem das notificações,
a atualização de dirty e os efeitos de apresentação permanecem no adaptador.
O teste simulation-policies liga apenas dsp-core/Qt Core, sem Service ou GUI.
O estado geral e o restante do combate ainda pertencem ao Service; esta
extração não representa desacoplamento completo. Validação CI pendente.

## Fase 7 — validação geral

Fase 6.4 aprovada 12/12 no Linux. Nenhum arquivo de produção foi alterado.
O manifesto SHA-256 deriva do ZIP da fase 1 e protege 2578 arquivos, incluindo
catálogo (126 entradas), modelos, animações e demais recursos. A verificação
local do manifesto e o validador GLB existente passaram. O teste stability-stress
exercita 20 ciclos de 128 instâncias no núcleo, limites, snapshots, falha atômica
e remoção; registra tempo sem impor um limite de desempenho arbitrário.
CI inclui Linux Debug, Linux com ASan/UBSan no núcleo e compilação Windows x64
com testes sem GUI. Testes gráficos Windows, desempenho real com muitas janelas,
vazamentos em drivers/GUI e execução portátil ainda exigem validação específica.
Qt6 ausente localmente; aprovação C++ depende da CI. Service ainda concentra
estado e parte da integração desktop; não se recomenda ampliar o desacoplamento
sem necessidade concreta. Regras externas permanecem opcionais.

## Fase 7.1 — diagnóstico Windows

Linux 14/14; Windows 8/9, interactions com SEGFAULT. O teste concentrava 36
InteractionManager locais, cada qual com arrays de 512 partículas e 64
projéteis. A hipótese principal é esgotamento da pilha padrão do MSVC.
Os managers do teste agora têm armazenamento dinâmico com RAII, preservando
referências, ordem e verificações. Marcadores stderr identificam o cenário.
Nenhum código de produção alterado; confirmação depende da CI Windows.

## Fase 8.1–8.3 — piloto de regras externas

`rules/Pixie.json` e `rules/HighPixie.json` são lidos no início do Service,
priorizando a pasta do executável. Ausência ou erro de validação mantém a
regra interna original e emite aviso. Reiniciar para aplicar alterações.
Formato 1: species, cooldown_ms, nearby, padding e behaviors ordenados.
Tipos permitidos: heal (amount), particle (kind=aura, vx, vy, seconds,
color ARGB inteiro), status (effect=defense/slow/freeze, seconds).
Limites: 64 KiB, 16 passos, cooldown 100–3600000 ms, alcance até 1000,
cura 1–10000, partículas até 10 s, status até 60 s. Campos desconhecidos
são rejeitados. Não há scripts, execução de comandos ou migração de versões.
Apenas Pixie e HighPixie são carregados externamente nesta entrega; demais
interações, catálogo e snapshots permanecem intactos. Scripts de empacotamento
copiam rules; seus dois hashes no manifesto foram atualizados deliberadamente.
O teste external-rules compara efeitos e partículas e rejeita entradas inválidas.
CI C++ pendente; Qt6 não disponível localmente.
