# Herobrine — encontro normal e quatro cenários manuais

O encontro normal e os quatro cenários utilizam a mesma introdução em
Service::beginHerobrineIntro / advanceHerobrineIntro, o mesmo player
(BossAudio.h), minimização (HerobrineDesktop.h) e startBattle(..., true).
Não há mais uma implementação paralela da música/introdução.

A raridade, os cinco avistamentos, a verificação de 1% por minuto, os
critérios de equipe, os níveis, habilidades, IA, arena e desbloqueio de
Herobrine continuam os originais. Ao disparar o encontro, o sistema
ajusta o áudio para 50% e desativa o mudo. A música original começa em
loop. Durante cinco segundos a simulação fica suspensa sem mudar a
preferência de pausa do usuário. Após esse intervalo são minimizadas as
janelas dos aplicativos (quando allowDesktopActions está habilitado).
Após a solicitação de minimização, há 200 ms para o gerenciador de
janelas responder; então a batalha é iniciada. O jogador mantém a
tática que tinha configurado. A música continua durante o combate,
inclusive na seleção manual, e termina com a batalha, cancelamento
ou fechamento do DSP. Não há mais um segundo disparo da música na vitória.

Linux: wpctl, pactl ou amixer para o mixer; mpv, ffplay ou cvlc para
reprodução. Windows: Core Audio e MCI. X11 e Windows suportam a
minimização; outros backends podem não suportar. Se nenhum player
conseguir iniciar, o encontro é cancelado com diagnóstico. Se o mixer
falhar, a reprodução é tentada com volume reduzido quando suportado.
A opção de minimizar janelas do DSP é respeitada. O volume não é
reimposto continuamente.

## Cenários interativos

Encerre o DSP normal e execute um cenário por vez:
```sh
./build-linux/dsp-desktop-tests --herobrine-scenario 1
./build-linux/dsp-desktop-tests --herobrine-scenario 2
./build-linux/dsp-desktop-tests --herobrine-scenario 3
./build-linux/dsp-desktop-tests --herobrine-scenario 4
```

1. Steve nível 10
2. Steve nível 30
3. Steve nível 70
4. DemiFiend, Sonic, Creeper e Enderman, todos nível 70

O teste usa dados temporários, cinco avistamentos, HP/SP completos,
tática manual e nenhuma instância aleatória. Herobrine mantém sua IA.
Nenhum JSON ou save normal é modificado. A minimização é explicitamente
habilitada apenas no cenário interativo.

## Regressões automatizadas

```sh
ctest --test-dir build-linux -R '^herobrine-' --output-on-failure
```

Os quatro testes de cenário executam a introdução de produção em modo
silencioso, sem modificar o volume ou minimizar aplicativos, verificando
a duração, ausência de batalha/overlays antes da revelação, bloqueio de
batalha concorrente, cancelamento, níveis, equipes, HP/SP e tática.
O teste herobrine-audio-lifecycle valida fallback, reinício em EOF e
parada usando processos simulados. Não valida saída física de áudio.
Fichas ausentes ou incapazes de atingir o nível pedido causam erro
interativo e skip no CTest (77). Utilize o catálogo atualizado para
validar os quatro cenários. Todos os testes anteriores são preservados.
