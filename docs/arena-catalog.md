# Catálogo externo de cenários

O DSP carrega somente os JSONs de `catalog/arenas/` na inicialização, no
mesmo diretório de catálogo usado para os personagens. Nenhum cenário
ou associação de chefão é embutido no executável. Os 14 cenários comuns
e sete de chefões originais foram migrados; suas imagens e quadros
continuam em `vfx/arena/` e são instalados com a distribuição portátil.

Exemplo: `catalog/arenas/minha-floresta.json`

```json
{"version":1,"id":"minha-floresta","name":"Minha floresta","boss":null,"image":"vfx/arena/floresta.png"}
```

O campo `boss` é obrigatório: `null` indica cenário comum; uma string
como `"Herobrine"` vincula o cenário ao ID exato do personagem. O ID do
cenário deve coincidir com o nome do JSON sem extensão. Caminhos de
imagem são relativos à raiz da instalação (a pasta que contém catalog/
e vfx/); devem apontar para arquivos de imagem dentro dessa raiz.
Múltiplas definições para um mesmo chefão são sorteadas entre si.
Após desbloquear um chefão, seus cenários também entram no sorteio
normal, como antes. A prévia do painel lista os cenários comuns.

Para compatibilidade com catálogos antigos, opcionalmente inclua `"animation": {"rect":[x,y,largura,altura],
"intervalMs":100,"frames":["vfx/arena/quadro-00.png", "vfx/arena/quadro-01.png"]}`.
O retângulo usa coordenadas da imagem original. Cada quadro é desenhado
sobre esse retângulo, em loop, com o intervalo informado. Consulte os
JSONs de temple, desert e waterfront para os exemplos já existentes.

Para múltiplas animações, use `animations` em vez de `animation`:

```json
{"version":1,"id":"floresta","name":"Floresta","boss":null,"image":"vfx/arena/floresta.png","animations":[{"rect":[0,0,40,40],"intervalMs":100,"frames":["vfx/arena/fogo-00.png","vfx/arena/fogo-01.png"]},{"rect":[80,20,40,40],"intervalMs":250,"frames":["vfx/arena/agua-00.png","vfx/arena/agua-01.png"]}]}
```

Cada camada tem seu próprio retângulo, intervalo e sequência de quadros.
As camadas são desenhadas na ordem do array, com as últimas sobre as primeiras.
Não há limite fixo de camadas; memória e desempenho do computador são os limites práticos.
O limite anterior de 512 quadros por camada e intervalo de 16 a 60000 ms permanece.
Uma lista vazia representa um cenário estático. Não combine `animation` e `animations` no mesmo JSON.
Uma camada inválida invalida a definição inteira. As animações usam tempo decorrido independente e atualização de apresentação de 16 ms.

## GIF e sprite sheet

Para usar um GIF como fundo inteiro, basta indicar o arquivo em `image`:

```json
{"version":1,"id":"castelo","name":"Castelo","boss":null,"image":"vfx/arena/castelo.gif"}
```

O GIF repete continuamente e usa os intervalos dos próprios quadros (100 ms para intervalos não positivos). A apresentação é atualizada a cada 16 ms. É necessário o plugin GIF do Qt disponível na instalação.

Para usar uma folha de sprites como fundo, substitua `image` por `spriteSheet`:

```json
{"version":1,"id":"portal","name":"Portal","boss":null,"spriteSheet":{"image":"vfx/arena/portal.png","columns":4,"rows":2,"frameCount":8,"intervalMs":100}}
```

As células devem ter dimensões iguais; a imagem deve ser divisível exatamente pelas linhas e colunas. A ordem é da esquerda para a direita, de cima para baixo. `frameCount` é opcional (usa todas as células por padrão). As coordenadas das camadas usam a dimensão de uma célula, não a folha inteira.

Os formatos também podem ser combinados nas camadas:

```json
{"version":1,"id":"floresta","name":"Floresta","boss":null,"image":"vfx/arena/floresta.gif","animations":[{"rect":[0,0,40,40],"gif":"vfx/arena/fogo.gif"},{"rect":[80,20,40,40],"spriteSheet":{"image":"vfx/arena/agua.png","columns":4,"rows":2,"frameCount":7,"intervalMs":150}},{"rect":[120,20,40,40],"intervalMs":200,"frames":["vfx/arena/nuvem-00.png","vfx/arena/nuvem-01.png"]}]}
```

Cada camada deve ter exatamente uma fonte: `frames`, `gif` ou `spriteSheet`. O intervalo da folha fica dentro de `spriteSheet`; GIF usa o intervalo original. O fundo deve ter exatamente uma fonte: `image` ou `spriteSheet`. As imagens são decodificadas quando o cenário é aberto; GIFs longos e folhas grandes podem consumir bastante RAM. Não há limite fixo de camadas.

Para adicionar, modificar ou remover, altere os arquivos e reinicie o
DSP. Não é necessário recompilar. Não há fallback para cenários
embutidos: um catálogo vazio, ausente ou sem cenário elegível permite
batalhar normalmente, sem fundo. JSONs inválidos ou com imagens
inexistentes são ignorados com aviso. A ausência de um cenário de
chefão não altera atributos, desbloqueio ou raridade do chefe.

Os testes anteriores foram mantidos. O teste `arena-catalog` verifica
seleção por metadados, desbloqueio, animação, remoção, JSON inválido,
imagens externas, catálogo vazio e prevenção de repetição. Os antigos
hashes de imagens de fundo não são exigidos pelo asset-integrity porque
elas agora são editáveis; os demais hashes continuam verificados.
O recurso compilado de fonte, aparição rara de Herobrine e música
continuam inalterados. O manifesto adicional arena-resource-baseline
registra a remoção das imagens do QRC sem sobrescrever a baseline local
de personagens.
