# Inventário técnico do projeto fornecido

Análise realizada antes da refatoração, a partir do ZIP original. Os documentos do ZIP
foram tratados como material do projeto; o pedido foi extraído separadamente de `Texto colado.txt`.

- Fontes originais examinadas: `src/main.cpp`, `src/OverlayWidget.h`,
  `src/OverlayWidget.cpp`, `portable/launcher.cpp` e `portable/pack.py`.
- Build e documentação examinados: `CMakeLists.txt`, `resources.qrc`, `README.md`,
  referências e avisos de terceiros em `licenses`.
- Modelo: COLLADA 1.4.1, unidades em polegadas (`meter=0.0254`), eixo Z para cima,
  2 geometrias, 2 controladores de skinning, 92 nós e 88 nós declarados JOINT.
  Assimp triangula/separa por material em 13 meshes com 60 joints ponderados.
  A conversão para Blender produz 62 ossos, incluindo pais não diretamente ponderados.
- Nenhum canal `<animation>` no DAE. O idle é inteiramente procedural no C++:
  seno com período de dois segundos, movimento do corpo em Bone5, compensação nas pernas
  Bone7/8, tornozelos Bone87/83 e balanço dos braços Bone22/23 e Bone43/24.
- Não é necessário inventar um rig: o skinning e o esqueleto fornecidos são reutilizados.
- Sete texturas RGBA: cinco de 32×32 e duas de 64×64. Caminhos do DAE apontam para
  `images`; o renderizador original resolve pelo basename junto ao modelo.
- Selo: 16 PNGs em `resources.qrc`, desenhados com QPainter a 10 fps, por 1,6 s.
  Modelo oculto até 800 ms, crescimento vertical por 220 ms com silhueta branca;
  a seguir texturas e iluminação. Recursos e sequência foram preservados.
- Janela original: QOpenGLWidget, OpenGL core 3.3, alpha de 8 bits,
  FramelessWindowHint, WindowStaysOnTopHint e Tool. Fundo translúcido, máscara
  aproximando silhueta para o input X11; tamanho de 280×375, atualização de 30 fps.
  Arraste e menu direito fazem parte do código reaproveitado.
- Distribuição Windows original: CMake instala assets, runtime dependencies e Qt deploy;
  launcher Win32 cria pasta temporária UUID, extrai payload próprio, chama
  `jack-frost.exe`, espera seu encerramento e remove o temporário. O packer Python
  anexa nome/tamanho/conteúdo e um rodapé JFPACK01. O formato antigo espera um único
  processo GUI; não é usado pelo novo CLI/daemon. Fontes preservadas.
- Reaproveitados: carregador Assimp, shader/skinning, matrizes de bind, conversão de
  eixos, UVs e texturas, idle, selo, máscara e janela, destruição de recursos GL,
  lógica básica de arraste, capture-frame e licenças.

## Ambiente e alternativas verificadas

Debian 13 x86_64; g++ 14.2, Qt 6.8.2, Assimp 5.4.3, GLM e Blender 4.3.2.
CMake e headers ausentes inicialmente foram preparados apenas em `work`, por pip e
extração de pacotes Debian, sem instalar serviços ou alterar a configuração global.
O Blender 4.3.2 não dispõe de `bpy.ops.wm.collada_import`. Um conversor C++ usando
Assimp cria um GLB intermediário; Blender importa esse arquivo, reutiliza o esqueleto,
bakeia ações e exporta GLB/JSON. O DAE original não é regravado.

Renderização foi testada em servidor X11 Xvfb local, com Mesa por software.
Isso testa OpenGL e fluxo real de processos/IPC, mas não substitui validação de
composição/transparência, atalhos e interação em todos os gerenciadores de janelas.
Posteriormente, foram preparados MinGW x64 e dependências Windows; o PE foi compilado e
executado pelo Wine. Veja `WINDOWS.md`. Nenhum teste Windows nativo foi executado. Nenhum serviço de IA real foi chamado.
