# Interações personalizadas no Windows

A versão anterior do Creeper foi substituída pelo registro em
`src/CreeperInteraction.h`. O gatilho continua usando a silhueta, o preparo
leva 3,65 s, o arraste permanece permitido durante o preparo e o dano é
sorteado por alvo na faixa de 100 a 300. A faixa vertical continua alcançando
toda a largura. A fumaça e os fragmentos usam o pool do overlay.
`allowDesktopActions` controla a solicitação da minimização da janela ativa.

Arquivos de personagens em `src/interactions/`: o Enderman teleporta ao
passar o cursor por cima e deixa partículas roxas; Pixie e High Pixie curam
demônios próximos, com cura mais forte para High Pixie. Quando o gatilho é a
proximidade de outro demônio, o Enderman se teleporta junto com o vizinho elegível
mais próximo. Os dois recebem o mesmo deslocamento, escolhido para seus corpos
caberem na área útil da tela. As partículas marcam a origem e a chegada.

Arquivos alterados: `src/Service.h`, `src/Service.cpp` e
`tests/interaction_tests.cpp`. As integrações e as pendências da base
estão descritas em `docs/INTERACOES-FASE-1.md`; onde esse guia menciona a
implementação antiga do Creeper, prevalece esta atualização.

Teste manual no Windows: aproxime o cursor do Creeper, arraste durante o
preparo e confira a explosão. Repita desligando a opção durante o preparo.
Passe o cursor sobre o Enderman e aproxime a Pixie de um demônio ferido.
No Linux, essas interações ficam desativadas.
