# Editar os sprites dos itens do DSP

O catálogo externo fica em `catalog/items/`. Cada JSON define um item, seu
efeito e a aparência em `visual`. Os PNGs são relativos a esse diretório.
Não é preciso reeditar o código C++ para trocar a imagem.

## Onde ficam as imagens atuais

- `catalog/items/assets/pickups/item-sprites-atlas.png` — espada, cogumelo,
  gelo, raio, coração e sprites animados de ídolo, caveira e reserva de SP.
- `catalog/items/assets/pickups/item-placeholder-replacements.png` — demais
  ícones de precisão, batalha imediata, defesa, evasão, amor, pesadelo,
  pânico, taint e veneno.
- `catalog/items/assets/pickups/doom2-soul-sphere.png` — esfera.
- `catalog/items/assets/kamidogu/` — seis imagens separadas:
  earthrealm.png, chaosrealm.png, edenia.png, netherrealm.png,
  orderrealm.png, outworld.png.

A lista exata de arquivos referenciados por cada JSON pode ser conferida com:

```bash
python3 - <<'PY'
import json
from pathlib import Path
for p in sorted(Path("catalog/items").glob("*.json")):
    o = json.loads(p.read_text())
    v = o["visual"]
    print(p.name, v.get("path"), v.get("rect"), v.get("sizePx"))
PY
```

## Substituir uma imagem sem recortar atlas

Por exemplo, salve a espada recortada manualmente como
`catalog/items/assets/pickups/beam-sword.png`. Em
`catalog/items/attack-up.json` substitua apenas o objeto `visual` por:

```json
"visual": {
  "type": "image",
  "path": "assets/pickups/beam-sword.png",
  "sizePx": 96
}
```

Mantenha `id`, `name` e `effect` intactos. Para um PNG independente,
remova `rect`, `frameCount`, `frameWidth` e `frameHeight` de `visual`.
Para sprites animados em atlas, `rect` é [x,y,largura,altura] em pixels
e os parâmetros dos frames devem combinar com a nova imagem. A resolução
do PNG é independente do tamanho de apresentação: `sizePx` define a
caixa de renderização em pixels lógicos (12–128, normalmente 80–96).
Use PNG com alfa transparente, sem restos de outros sprites.

O DSP carrega o catálogo ao iniciar. Edite o catálogo do checkout (build
local usa esse catálogo quando não há um catálogo ao lado do executável).
Em uma instalação que tem `catalog/` ao lado do executável, edite essa
cópia ou use `DSP_CATALOG_PATH=/caminho/para/catalog`. Reinicie o DSP
após qualquer edição; não é necessário recompilar apenas por trocar imagens.
