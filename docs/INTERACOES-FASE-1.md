# Interações personalizadas — Fase 1

O loop que executa interações no DSP está habilitado apenas no Windows. O Creeper
ainda usa sua implementação anterior no Windows e será registrado no gerenciador
na Fase 2. No Linux, seu gatilho também está desativado.

- `src/InteractionManager.h` e `src/InteractionManager.cpp` contêm a interface,
  o contexto de leitura, gatilhos, estados, cooldown, limites, eventos tipados,
  partículas reutilizáveis e o acesso à minimização opcional do Windows.
- `src/Service.h` e `src/Service.cpp` ligam o gerenciador ao loop, ao overlay e
  às operações de HP e posição. O painel controla a minimização.
- `src/Core.cpp` contém os padrões de configuração.
- `tests/interaction_tests.cpp` e `CMakeLists.txt` incluem o teste `interactions`.

## Conferência manual

1. No Windows, invoque o Creeper fora de batalha. Desligue **Minimizar janelas por
   interação** e confira que a explosão acontece sem minimizar a janela ativa.
2. Desligue **Interações dos demônios** durante a preparação e observe que a
   preparação é cancelada.
3. No Linux, confirme que a opção está indisponível e que aproximar o cursor do
   Creeper não dispara a interação.
4. Com o projeto compilado, rode `ctest --test-dir build -R '^interactions$' --output-on-failure`.

## Pendências

O framework ainda precisa dos gatilhos de sequência e temporização aleatória,
da publicação de todos os eventos de entrada, dos efeitos temporários com
empilhamento/imunidade, da ressurreição e dos efeitos visuais específicos além do
desenho básico de partículas. Intensidade e permissões individuais têm chaves
de configuração, mas ainda não têm controles no painel. O limite global vale
para interações registradas no gerenciador, após a migração de cada personagem.
Os testes de 60 FPS e de memória em sessão gráfica ainda não foram realizados.
