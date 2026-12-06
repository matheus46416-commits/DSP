# Fase 8.11 — propriedades visuais
Edite `catalog/characters/<id>.json` e reinicie o DSP. A seção `visual` vazia mantém o comportamento anterior.

Exemplo para sprites:
```json
"visual": {
  "width": 120,
  "height": 150,
  "preserveAspectRatio": true,
  "scale": 1.0,
  "offsetX": 0,
  "groundOffsetY": 0,
  "nameOffsetY": -5,
  "sourceFacesLeft": false,
  "animationOverrides": {"walk": {"scale": 1.15, "offsetX": 0, "offsetY": -3}}
}
```
Dimensões em pixels lógicos, antes da escala por frame; com proporções preservadas, encaixa no retângulo informado. Sem dimensões, mantém o tamanho anterior. Escalas de 0.1 a 4; dimensões de 1 a 2000; deslocamentos de -500 a 500. Valores numéricos inválidos usam padrões. Deslocamento positivo Y desce. Escalas geral, por ação e por frame multiplicam-se. Para modelos 3D, `visual.scale` e escala por ação funcionam; use os campos existentes `renderSize`, `pitch`, `yaw` para tamanho e orientação. `viewportScale` controla a janela e a área de movimentação; aumente-o se houver recorte. Dimensões e deslocamentos de sprite não se aplicam a 3D. `sourceFacesLeft` não altera as exceções de animações direcionais ou frontais. A área clicável continua derivada do desenho existente. Use `spriteActions` para recortes, duração, ancoragem e escala por frame; não duplique esses campos. Alterações de velocidade 3D, área clicável independente, posição de efeitos e sincronização visual ainda requerem trabalho adicional. Nenhuma alteração de duração de combate nesta etapa.
