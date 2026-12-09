# Adicionando personagens sem recompilar

O catálogo moderno do DSP carrega os arquivos `catalog/characters/*.json` ao iniciar. Para adicionar um personagem novo, não é necessário alterar C++, CMake ou recompilar o executável: crie uma definição JSON e coloque os recursos referenciados nos caminhos indicados.

## Arquivos

- Definição: `catalog/characters/<id>.json`
- Modelo 3D: caminho relativo à raiz do repositório, por exemplo `models/NovoPersonagem.glb`
- Retrato: opcional; quando ausente, o DSP pode gerar a prévia a partir do modelo
- Animações GLB: nomes dos clipes incorporados no arquivo, associados às ações semânticas em `animationClips`

O nome do arquivo deve ser exatamente `<id>.json`, e a propriedade `id` deve corresponder ao nome do arquivo. O DSP lê os arquivos novamente ao iniciar; depois de adicionar ou alterar uma definição, reinicie o programa.

## Dados configuráveis

A definição JSON pode conter identidade, lore, raça, alinhamento, nível inicial, atributos, afinidades, habilidades, custos, efeitos suportados pelo sistema de batalha, progressão, modelo, escala, ações de animação e mapeamento de clipes.

Exemplo de mapeamento de animações:

```json
{
  "animations": ["idle", "idle_low_hp", "attack", "special_attack", "hurt", "victory"],
  "animationClips": {
    "idle": "b00",
    "idle_low_hp": "b02",
    "attack": "b03",
    "special_attack": "b04",
    "hurt": "b01",
    "victory": "b0f"
  },
  "skillAnimations": {
    "physical": "attack",
    "freikugel": "special_attack"
  }
}
```

`animationClips` associa uma ação semântica a um nome de animação real dentro do GLB. `skillAnimations` permite escolher a ação visual por habilidade; assim, uma habilidade física especial pode usar `special_attack` sem transformar o ataque padrão em especial.

Clipes que ainda não têm uma ação definida podem ser documentados em `reservedAnimationClips`. Esse campo é apenas informativo: o DSP não os reproduz até que sejam associados a uma ação em `animationClips`.

## Limite entre dados e código

Adicionar um personagem, trocar seu modelo, ajustar seus atributos, escolher habilidades cujos efeitos já são suportados e associar suas animações não exige recompilação.

As interações fora de batalha são diferentes: `externalInteraction` pode configurar os comportamentos que o DSP já implementa. Uma interação inédita que exija um novo comportamento C++ precisa ser programada e compilada. O mesmo princípio vale para um efeito de batalha realmente novo que não possa ser descrito pelos efeitos genéricos já suportados; habilidades que usam esses efeitos existentes continuam sendo apenas dados.

O catálogo e o audit de CI validam as definições e os mapeamentos. Modelos e demais arquivos binários precisam estar presentes nos caminhos declarados.


## Escala e reprodução dos modelos GLB

Quando há `animationClips`, o modelo é enquadrado diretamente a partir da geometria na pose de repouso, incluindo pesos, matrizes inverse-bind e partes rígidas, sem achatar nem reimportar a cena animada. `renderSize` passa a indicar a extensão visual pretendida (o maior valor entre a altura e a diagonal horizontal), não um multiplicador das unidades do GLB. A cena original e suas animações são preservadas. Poses extremas precisam de validação visual para verificar cortes.

O idle importado usa o relógio contínuo do renderizador; ações não cíclicas mantêm o último quadro ao atingir a duração do clip. Componentes ausentes preservam os valores originais do nó. Ações sem clip associado recorrem ao idle. Modelos externos ausentes são relatados como não validados pelos testes de animação; os arquivos devem estar presentes para a validação completa do catálogo.

A paleta GLB distingue matrizes inverse-bind diferentes para o mesmo nome de osso e mantém partes rígidas ligadas ao nó proprietário. O limite é de 255 matrizes não-identidade; um modelo que o exceda é rejeitado com diagnóstico, sem alterar a configuração do shader.

## Tamanho individual (2D e 3D)

Edite o campo numérico `size` na raiz da ficha em `catalog/characters/<id>.json`. Exemplos: `"size": 0.5` (metade), `"size": 1.0` (tamanho original), `"size": 1.5` (50% maior). Faixa aceita: 0.25 a 3.0; ausência equivale a 1.0. Reinicie o DSP após editar; não é necessário recompilar. A escala é aplicada ao modelo/sprite, preservando proporções, clipes e HUD independente. `renderSize` continua sendo o enquadramento de referência do 3D, `viewportScale` a escala da área lógica, e `visual.scale`/overrides ajustes visuais avançados. Prefira alterar apenas `size` para um redimensionamento geral. Para sprites, os limites de enquadramento opcionais `visual.spriteFitWidth` e `visual.spriteFitHeight` substituem os valores automáticos. Configurações interativas de tamanho do Crash continuam relativas ao tamanho definido na ficha.

## Voo e sexo

Na raiz da ficha, `"airborne": true` permite deslocamento aéreo sem a gravidade normal do personagem terrestre; `false` mantém o comportamento terrestre. O padrão é `false`. O campo `"sex"` aceita `"male"` (macho), `"female"` (fêmea), `"sexless"` (sem sexo) e `"unspecified"` (não informado, padrão). Sexo é metadado da ficha e da consulta de catálogo; não altera atributos, aparência ou comportamento automaticamente. O motor não deduz sexo pelo modelo. Fichas antigas continuam válidas. Abra `python3 tools/character_editor.py` e selecione uma ficha. O botão **Tamanho / voo / sexo** aplica as três propriedades ao JSON atualmente aberto; **Salvar ficha** grava a definição. Todos os outros campos permanecem editáveis no texto JSON. Reinicie o DSP para carregar as alterações.
