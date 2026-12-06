# Referência visual do DSP

Consulte primeiro o arquivo `misc.zip` desta pasta ao criar partículas, efeitos,
projéteis, golpes e interações personalizadas. Procure uma folha ou sequência
adequada antes de desenhar um efeito do zero. Se houver um recurso adequado,
use os frames necessários e documente a origem, o recorte e a ordem.
Para pixel art, mantenha a escala inteira e evite suavização.

Mantenha esta pasta inteira, inclusive `misc.zip`, no projeto e em todos os
pacotes de fontes e portáteis do DSP. Os recortes utilizados no jogo também
ficam nos diretórios de recursos das respectivas funcionalidades.

Para regenerar os recortes de efeitos, execute
`python tools/extract_vfx.py docs/referencias/misc.zip` na raiz do projeto,
com Pillow instalado no ambiente de desenvolvimento.

## Skin do Zombie de Minecraft

Origem: `vfx/entity/zombie/zombie.png` dentro de `misc.zip`, textura de
Minecraft (Mojang). O arquivo original fica preservado dentro do ZIP.
`models/Minecraft/MinecraftZombie/steve.png` usa essa textura com as faces
dos membros esquerdos espelhadas e transferidas para as regiões UV usadas
pela malha de Steve, na resolução original de 64 × 64.

### Ícones do Press Turn

Os sprites `vfx/sprites/press-turn-red.png` e `vfx/sprites/press-turn-blue.png`
vêm da folha `PlayStation 2 - Shin Megami Tensei_ Nocturne - HUDs - Battle HUD.png`
em `misc.zip`. Os recortes são (514, 37, 33, 55) e (548, 37, 33, 55),
respectivamente. Cada cor tem um quadro. O DSP alterna a opacidade dos
ícones preservados e usa filtro de vizinho mais próximo.
