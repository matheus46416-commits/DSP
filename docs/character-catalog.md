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

## Altura individual (2D e 3D)

`"targetHeightPx": 140` define a altura desejada da silhueta de referência em pixels lógicos. Use um inteiro entre 48 e 260. O motor deriva uma escala uniforme, com teto de 260 px, 28% da altura útil do monitor, 45% da largura e 10% de sua área (retângulo de referência). O resultado pode ser menor se esses limites exigirem. Sprites usam a primeira silhueta visível do idle; GLBs e demais 3D usam uma captura interna de idle antes de qualquer quadro visível da invocação. O quadro de medição é descartado, e o zoom fica fixo durante toda a vida da instância. A escala é fixa nas demais poses; suas silhuetas podem variar. `size`, `renderSize`, `viewportScale` e ajustes visuais antigos continuam disponíveis para compatibilidade; `targetHeightPx` prevalece sobre `size` e dimensões manuais dos sprites. A hitbox explícita continua independente. Fichas antigas sem altura mantêm o tamanho anterior; use o editor para convertê-las. A configuração global `desktopScale` aceita 0.8 a 1.2, sujeita aos mesmos limites para fichas com altura. Para alterar: `DSP config set desktopScale 1.2`.

## Voo e sexo

Na raiz da ficha, `"airborne": true` permite deslocamento aéreo sem a gravidade normal do personagem terrestre; `false` mantém o comportamento terrestre. O padrão é `false`. O campo `"sex"` tem três valores: `"male"` (macho), `"female"` (fêmea) e `"object"` (objeto). O padrão técnico para fichas sem campo é objeto, sem deduzir o sexo pela aparência. Os valores antigos sexless e unspecified são lidos como object por compatibilidade e convertidos ao salvar pelo editor. A interface só oferece as três opções novas. Sexo é metadado da ficha e da consulta de catálogo; não altera atributos, aparência ou comportamento automaticamente. O motor não deduz sexo pelo modelo. Fichas antigas continuam válidas. Abra `python3 tools/character_editor.py` e selecione uma ficha. O botão **Altura / voo / sexo** aplica as três propriedades ao JSON atualmente aberto; **Salvar ficha** grava a definição. Todos os outros campos permanecem editáveis no texto JSON. Reinicie o DSP para carregar as alterações.

## Conversão inicial do catálogo

`python3 tools/initialize_character_heights.py` apenas lista propostas. Com `--apply`, cria backup fora do projeto e escreve alturas somente nas fichas que não têm `targetHeightPx`. Usa a ordem relativa de `ESCALAS.md`, comprimida para o desktop; para personagens sem referência usa 140 px provisórios, sem afirmar que sejam suas alturas oficiais. Alturas previamente escolhidas são preservadas. Reinicie o DSP e valide a aparência. Nenhuma nova definição precisa ser adicionada ao código.

### Regressão de altura e invocação

`targetHeightPx` prevalece também sobre os multiplicadores antigos `visual.scale` e `visual.animationOverrides.*.scale`. A escala de cada quadro de sprite definida na própria sequência continua sendo um ajuste do recurso. O teste `roster-rendering` mede a invocação antes e depois de 1,6 s, e verifica a escala fixa durante todas as ações amostradas. Para exigir altura explícita em **todas** as fichas ativas, execute `python3 tools/initialize_character_heights.py --apply` (preserva alturas existentes) e `DSP_REQUIRE_TARGET_HEIGHT=1 ctest --test-dir build-linux -R '^roster-rendering$' -V`. Fichas antigas sem altura continuam legíveis por compatibilidade, mas reprovam nessa validação estrita. O serviço não carrega personagens de manifests antigos, mesmo se o caminho for configurado por variável de ambiente.

A regressão do HUD captura os pixels do corpo no mesmo framebuffer, imediatamente antes do desenho do HUD, para não comparar posições diferentes durante movimentação de janelas nativas. A invocação é verificada com relógio de pose fixo e relógio de invocação variável; os demais testes amostram as animações em movimento. O envelope de repouso/locomoção é preparado junto com a altura, não recalculado durante a queda.

## Alturas escolhidas pelo usuário

As tabelas `tools/nocturne_target_heights.json` (197 personagens) e `tools/extra_target_heights.json` (37 personagens: 19 modelos 3D externos ao Nocturne, 17 personagens de Doom e HollowKnight) contêm 234 identificadores únicos, sem duplicatas. No catálogo local completo, execute `python3 tools/apply_nocturne_heights.py --apply`. O nome do comando foi mantido por compatibilidade. O script valida todas as fichas antes de gravar, altera somente `targetHeightPx`, faz backup fora do projeto e confirma os 234 valores gravados. Fichas ausentes interrompem a operação antes de qualquer escrita. Todos os personagens não listados permanecem intactos. Não é necessário recompilar: reinicie o DSP. O script é separado da atualização inicial de alturas porque esta última preserva valores existentes, enquanto a presente lista deve substituí-los. `--self-test` usa exclusivamente fichas temporárias e verifica os valores, preservação dos demais campos, backups, idempotência e ausência de fichas.
