# Definições externas de personagens — etapa inicial

O catálogo em `catalog/characters/*.json` é carregado na inicialização quando a pasta existe. Cada arquivo contém os campos originais de `catalog/demons.json`, mais `version: 1`. O catálogo agregado permanece como referência e para ferramentas antigas; não é necessário editá-lo para alterar personagens em execução. A pasta é incluída pelos empacotadores existentes. Reinicie o DSP após editar.

Campos opcionais: `portrait` (caminho relativo à raiz), `spriteActions` (objeto ação → lista ordenada de caminhos PNG), `moveAnimations` (objeto nome interno da habilidade → ação de sprite). Sem configuração específica, as animações existentes continuam em uso. Exemplo: `"spriteActions": {"ice_cast": ["models/example/frame-01.png"]}, "moveAnimations": {"bufu": "ice_cast"}`. Os tempos atuais são mantidos. `externalInteraction` contém a regra versionada de Pixie/HighPixie; outras interações ainda usam C++. `clipPath` aponta para o arquivo de clipes 3D existente. Retrato explícito tem prioridade; sem retrato 2D usa idle e 3D mantém a apresentação anterior.

## Animações GLB

Para modelos GLB, `animationClips` associa cada ação semântica ao nome exato do clipe embutido no arquivo. O carregador valida esses nomes ao abrir o catálogo.

Ações reconhecidas nesta integração:
- `idle`: repouso normal.
- `idle_low_hp`: repouso alternativo quando HP está em 50% ou menos; só substitui o repouso quando o personagem não está andando nem executando outra ação.
- `attack`: ataque padrão, usado para habilidades físicas.
- `special_attack`: usado para habilidades não físicas quando o personagem possui esse mapeamento.
- `hurt`: dano comum.
- `critical_hurt`: dano recebido de um golpe crítico físico; se não estiver mapeado, o DSP usa `hurt`.
- `victory`: comemoração após vencer.

Exemplo:
```json
"animations": ["idle", "idle_low_hp", "attack", "special_attack", "hurt", "critical_hurt", "victory", "exorcise"],
"animationClips": {
  "idle": "b00",
  "idle_low_hp": "b02",
  "attack": "b03",
  "special_attack": "b04",
  "hurt": "b01",
  "critical_hurt": "b201",
  "victory": "b05"
}
```

`exorcise` pode continuar na lista de ações sem um clipe GLB próprio; nesse caso, a apresentação usa o repouso como pose-base enquanto a rotina de remoção existente termina. Ações não mapeadas não são inferidas a partir de nomes de clipe.

Pendências: migração de outros behaviors, validação mais abrangente de recursos e habilidades, duração/ancoragem por frame, animações 3D por habilidade, testes gráficos e CI. Não há sistema de mods.

## Fase 8.4
`externalInteraction` é a fonte editável para Pixie, HighPixie, Snowman, JackFrost, JackFrost2D e BlackFrost. `cursor_near` com `nearby` positivo combina os gatilhos por OU; com `cursor_idle` e `nearby: 0`, combina proximidade do cursor e inatividade por E. `nearest` limita a distância Manhattan exclusiva; `exclude_dragging` exclui alvos arrastados. `after_targets` aceita `work_area_snow`, `ice_marker` e `actor_snow` (os dois últimos recebem `color` ARGB inteiro). Regras ausentes ou inválidas usam a implementação interna. Arquivos antigos em rules/ permanecem como referência, não como configuração ativa. Interações não registradas anteriormente não são ativadas.

### Fase 8.6 — frames detalhados

`spriteActions` aceita listas de caminhos como antes, ou objetos de frame:

```json
{"spriteActions":{"ice_cast":[{"path":"models/example.png","rect":[0,0,32,32],"duration_ms":150,"anchor":[0.5,1],"offset":[0,-5],"scale":1}]},"moveAnimations":{"Bufu":"ice_cast"}}
```

O recorte é em pixels da imagem; a âncora é relativa ao frame; offset em pixels lógicos, espelhado horizontalmente; escala multiplica a escala padrão. Listas com objetos usam duração explícita (100 ms por padrão). Ações de locomoção repetem; ataques mantêm o último frame até o motor encerrar a ação. Em 3D, moveAnimations pode apontar para um clipe existente. Use a chave de movimento exibida pelo motor. A duração do turno e o instante de aplicação dos efeitos ainda são controlados pelo motor, não pelos frames.

### Fase 8.6.2 — instante do efeito de uma habilidade

`moveAnimations` aceita tanto a string anterior quanto um objeto. Exemplo:

```json
"moveAnimations": {
  "bufu": {"action":"ice_cast", "effect_frame":2},
  "dia": {"action":"heal_clip", "duration_ms":1200, "effect_ms":450}
}
```

`effect_frame` começa em 1 e exige uma sequência explícita de objetos em `spriteActions`, com duração por frame (100 ms por padrão). O efeito ocorre no início do frame indicado; a duração total é a soma dos frames. Para clipes 3D ou temporização explícita, use `effect_ms` e `duration_ms`, com efeito entre zero e a duração exclusiva. A duração máxima é 60000 ms. Não combine os dois tipos de marcador. Configurações temporais inválidas mantêm o momento original de resolução. A existência e decodificação dos recursos visuais continuam sendo tratadas pelo renderer; o motor não verifica a imagem ou o clipe ao calcular o instante. O tempo é amostrado por tick, não por evento de pintura. A resolução ocorre uma vez; o próximo turno aguarda o término da apresentação. Uma interrupção explícita da animação antes do efeito cancela a batalha, assim como a remoção do ator ou do alvo pendente (exceto alvos de ressurreição registrados). Nenhum personagem original recebe novos tempos automaticamente.

### Fase 8.9 — auditoria do catálogo distribuído

Execute `python tools/audit_characters.py` na raiz. O teste `catalog-audit` verifica os 126 IDs, equivalência de todos os campos originais com o catálogo agregado, atributos, habilidades, afinidades, caminhos com capitalização exata, cabeçalhos PNG, sequências convencionais obrigatórias, retratos, clipes JSON, recursos de equipamento e identidade das seis regras externas. A auditoria é de regressão do catálogo distribuído, não uma restrição do carregador em execução: alterações intencionais dos campos originais exigem revisão da referência de teste, mas não recompilação do DSP.

Resultado inicial: 100 personagens 2D, 26 3D, 621 entradas de habilidades, 1620 frames verificados, 26 retratos explícitos, 88 fallbacks de vitória 2D e seis regras externas. Snowman não tem lore original; sua descrição foi preservada. Nenhuma definição original foi alterada. Permanecem convenções de nomes de sprites e tratamentos visuais especiais em C++, além do manifesto move-sprites.json do DoomMarine. Não foram migrados nesta auditoria para evitar mudanças de apresentação não verificadas. A auditoria não decodifica integralmente PNGs nem valida dependências internas de todos os modelos 3D, e não substitui testes visuais ou de execução portátil.

### Fase 8.11.1 — ajustes adicionais

Exemplo de propriedades opcionais dentro de `visual`:

```json
{
  "autoExpand": true,
  "offsetX": 10,
  "groundOffsetY": -5,
  "animationSpeed": 1.0,
  "hitbox": {"width": 100, "height": 120, "offsetX": 0, "offsetY": 0},
  "effectOffset": {"x": 0, "y": -15},
  "animationOverrides": {"walk": {"animationSpeed": 1.2, "offsetY": 3}}
}
```

- Deslocamentos em pixels lógicos; Y positivo para baixo. O modelo 3D usa deslocamento de projeção.
- `animationSpeed` multiplica o tempo de amostragem dos clips 3D importados, sem alterar a duração lógica do combate. Animações procedurais não são abrangidas.
- `hitbox` restringe os eventos de clique/arraste/menu à interseção com a máscara visível; não altera a máscara nativa, não cria áreas clicáveis transparentes e não altera colisões. O painel de resultado permanece clicável.
- `effectOffset` desloca o efeito visual de batalha sobre o personagem, não as partículas externas do desktop.
- `autoExpand` adiciona margem simétrica estimada, limitada a 768 pixels por lado, sem alterar a escala da projeção original. Não garante ausência de recorte em todos os frames ou limites da tela. A posição da janela continua sendo a posição persistida; ativar a margem desloca o conteúdo em relação a essa origem.
- Todos os campos são opcionais; valores ausentes ou fora dos limites usam os padrões anteriores. Reinicie o DSP após editar.

### Fase 8.11.2

- `hitbox` pode incluir pixels transparentes dentro da janela; a máscara nativa é a união da forma visível e da área de entrada. A geometria física continua usando a forma visível. A área fora da hitbox mas dentro da forma visível ainda pode interceptar eventos nativos do sistema.
- `animationSpeed` também afeta amostragem de sprites e movimentos procedurais de pose; duração lógica, invocação e exorcismo não são reprogramados. Velocidades personalizadas podem alterar a relação entre pose e instante lógico de efeito.
- `effectOffset` também desloca visualmente partículas criadas durante start/update de interações, sem deslocar a posição lógica. Partículas globais, projéteis e efeitos sem ator não são deslocados automaticamente.
- `autoExpand` considera dimensões e deslocamentos dos frames carregados, com margem conservadora para rotação, além da hitbox. Limite de 768 pixels por lado permanece; não é uma garantia para todos os modelos 3D ou escalas extremas.
- Automação de validação visual adiada; testes de regressão mantidos.
