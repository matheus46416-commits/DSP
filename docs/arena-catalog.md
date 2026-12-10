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
