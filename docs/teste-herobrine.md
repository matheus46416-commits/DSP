# Herobrine — quatro cenários de teste manual

A versão normal continua com suas regras originais de raridade, aparições,
nível, habilidades, efeitos, IA e recompensas. O executável de testes usa
o mesmo Service, startBattle(..., true), arena e controle manual. Somente
o ambiente temporário de teste recebe cinco avistamentos, equipe com níveis
solicitados, HP/SP completos e nenhuma instância aleatória. Ações externas
do desktop ficam desabilitadas nesta sessão, exceto o ajuste de áudio
explicitamente solicitado para os cenários interativos. Nenhum JSON de personagem ou
save normal é modificado.

Compile normalmente. Encerre o DSP normal para evitar sobreposição visual.
Execute um cenário por vez:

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

Todos os aliados usam a tática manual. Herobrine mantém a tática original.
A iniciativa é determinada pelas regras normais. No turno do aliado, use
o menu de movimento manual do personagem ou o botão no painel Times.
Encerre pelo menu do DSP e execute o cenário seguinte. Cada execução
começa em uma pasta temporária de dados nova.

Os quatro testes automáticos conferem a composição, níveis, HP/SP,
táticas, início da batalha real e a espera manual quando o time aliado
começa. Eles não simulam uma vitória nem exigem interação humana:

```sh
ctest --test-dir build-linux -R '^herobrine-scenario-' --output-on-failure
```

Uma ficha ausente ou incapaz de atingir o nível pedido encerra o teste
interativo com erro explícito. O CTest registra esse caso como ignorado
(código 77), por exemplo no checkout histórico cujo DemiFiend começa no
nível 99. Para validar os quatro cenários use o catálogo Nocturne atualizado
com DemiFiend começando no nível 1. Nenhum personagem é rebaixado
artificialmente e os testes existentes não são alterados.

## Música e volume dos testes interativos

Ao iniciar qualquer cenário interativo, o teste extrai a música original `:/vfx/audio/herobrine.mp3`, ajusta o dispositivo padrão de saída para exatamente 50% e só então desativa o mudo. No Linux utiliza `wpctl`, `pactl` ou `amixer` e reproduz por `ffplay` ou `mpv`. No Windows utiliza Core Audio e MCI. A faixa de teste é encerrada ao terminar a batalha ou sair do programa; o volume fica no valor escolhido pelo usuário durante o teste, sem imposição contínua. Se não conseguir ajustar o volume ou iniciar o áudio, o cenário continua com uma mensagem explícita de diagnóstico. `--verify-start` verifica apenas a presença do recurso de áudio, sem tocar música nem alterar o volume. A rotina original de recompensa do Herobrine permanece intacta.
