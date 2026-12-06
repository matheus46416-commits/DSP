# Sprites por golpe

Os PNGs `move-*` foram extraídos do `UpdatedDoomSprites.wad` fornecido para o DSP.
O manifesto `move-sprites.json` associa o ID do golpe ao prefixo da sequência.
A ordem é E, F. Para punhos e motosserra, o quadro A antecede E e F como preparação. Usa-se a rotação 7, espelhada pelo DSP quando o ator olha à esquerda.
As origens horizontais dos quadros vêm dos offsets do WAD. As cores foram
aproximadas porque o PWAD não traz PLAYPAL.

| Variante | Conjunto do WAD | Créditos do WAD |
|---|---|---|
| fist | PLA1 | Mark Quinn |
| chainsaw | PLA0 | Mark Quinn e Xenaero |
| shotgun | PLA9 | Xim, Xenaero e The Skulltag Team |
| chaingun | PLA4 | Anthony Cole |
| rocket | PLA5 | Xim |
| bfg | PLA7 | Toke |

## Vitória

`victory-00.png` é uma pose frontal vinda da captura WEBP enviada pelo usuário.
O recorte usa uma máscara alfa e redução por vizinho mais próximo. O personagem
fica com os pés na mesma linha das demais poses, com a arma erguida durante a vitória.
