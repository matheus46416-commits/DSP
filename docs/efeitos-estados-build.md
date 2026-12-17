# Efeitos de estado e recuperação entre builds

Este documento descreve as alterações feitas no DSP para reaplicá-las a outra build do código-fonte. Os arquivos citados são relativos à pasta `DSP`.

## Aparência dos estados

`src/StatusAppearance.h` concentra as regras de aparência usadas pelo serviço e pelo renderizador. `appearanceTint()` retorna a tonalidade aplicada ao modelo. Os valores são RGBA normalizados e o último componente define a intensidade da mistura no shader.

- `charm`: rosa.
- `freeze`: azul.
- `poison`: roxo.
- `infection`: verde.
- `stone`: cinza integral, com mistura em intensidade 1.

`usesLowHpIdle()` identifica os estados que devem usar `idle_low_hp`: encanto, pânico, atordoamento, veneno, medo e infecção.

Em `src/OverlayRendering.cpp`, o shader recebe a tonalidade do estado de combate atual. A prioridade do brilho especial do Creeper é preservada. O restante das cores vem de `appearanceTint()` após a normalização dos nomes por `status::canonical()`.

Em `src/Service.cpp`, a animação `idle_low_hp` é selecionada durante encanto, pânico, atordoamento, veneno, medo ou infecção, desde que o personagem tenha esse clipe. A seleção respeita a animação de dano mantida por `heldHurt`.

## Ressurreição

`src/OverlayWidget.cpp`, em `OverlayWidget::showBattleEffect()`, consulta a resolução do efeito e a categoria visual. Quando a categoria é `revive`, limpa o ataque comum e inicia a sequência de ressurreição. A apresentação da ressurreição deve ser escolhida pela condição visual resultante, sem depender do nome da habilidade que a causou.

Para incluir novas habilidades ou aliases de ressurreição, atualize a resolução central em `src/NocturneVfx.h` e as regras de categoria em `src/StatusVfx.h`, em vez de adicionar casos isolados por nome em `OverlayWidget`.

A mesma regra de equivalência se aplica a encanto, veneno e infecção. A habilidade deve ser mapeada para a condição canônica correspondente antes de escolher cor, animação e efeito sobre o alvo.

## Testes

`tests/status_vfx.cpp` inclui verificações da tonalidade rosa de encanto, do cinza integral da petrificação e do uso de `idle_low_hp` para encanto e infecção. O alvo `dsp-status-vfx-tests` já está registrado no CMake.

Configure e compile uma build de teste com Qt 6 e as dependências normais do DSP:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target jack-frost-shimeji dsp-status-vfx-tests
QT_QPA_PLATFORM=offscreen QT_QPA_PLATFORMTHEME=generic ./build/dsp-status-vfx-tests
```

Para executar a suíte CTest completa, use `ctest --test-dir build --output-on-failure`.

## Arquivos alterados

- `src/StatusAppearance.h` contém as regras comuns de cor e animação.
- `src/OverlayRendering.cpp` aplica as cores no modelo renderizado.
- `src/Service.cpp` escolhe a animação de HP baixo para os estados indicados.
- `src/OverlayWidget.cpp` roteia efeitos de ressurreição para a apresentação `revive`.
- `tests/status_vfx.cpp` cobre regras de aparência e animação.

Copie as alterações desses arquivos para a outra build e confirme que as funções de resolução em `NocturneVfx.h` e `StatusVfx.h` contêm os aliases usados por essa versão do catálogo.
