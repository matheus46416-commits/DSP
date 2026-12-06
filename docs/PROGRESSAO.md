# Progressão do catálogo DSP

O catálogo em execução contém as 125 espécies de demons_full.json. Os atributos,
afinidades, níveis, skills e bônus de equipamento são os do anexo. Os caminhos e
metadados de renderização foram ligados aos modelos existentes. ZombieSMT usa a
malha do Zombie de SMT e os snapshots antigos de Zombie migram para ZombieSMT.
Crash foi reintegrado com a ficha da edição DSP-Crash, disponível no catálogo.

- DemonSpecies conserva a lista de skills e mapeia cada uma ao nível exigido.
  unlockedSkills(level) serve à IA e ao menu manual. skillFor consulta o limite
  também nas rotas especiais e nas passivas. O ataque básico genérico continua
  disponível quando a espécie não define uma skill physical.
- A invocação começa em minLevel. A progressão moderna vai até 99, com uma subida
  por vitória para os sobreviventes, sem XP. Os catálogos antigos de teste mantêm
  o limite legado de dez ganhos. HP, SP e atributos mantêm as fórmulas do DSP.
- Os estágios atingidos acumulam bonus, conservando a arma do estágio mais
  recente que declare weapon. A arma dá nome ao ataque básico no log. O campo
  critical é somado à chance de crítico desse ataque.
- O estágio visual é o último atingido. model substitui o caminho de modelo;
  texture ou skin indicam um arquivo relativo ao modelo. visualId identifica
  a aparência para que o overlay seja recarregado quando o estágio mudar.
  O anexo não fornecia esses campos. Os estágios receberam variantes da textura
  existente do personagem, sem geometria de espada ou armadura. Steve mantém a
  skin base no primeiro estágio.
- O controlador compara a lista liberada antes e depois da subida. Após LEVEL UP,
  a interface exibe um aviso por habilidade por 1,6 s com fade de 280 ms nas
  pontas. Depois abre o relatório. A fila visual é transitória.
- O snapshot continua persistindo levelsGained, HP e SP. Habilidades e equipamento
  são recalculados ao carregar; a derrota restaura o estágio do nível mínimo.

Testes: dsp-progression-tests cobre o novo catálogo, invocação, desbloqueio no
menu, acúmulo de equipamento, teto e restauração. dsp-core-tests usa um catálogo
de teste legado para preservar as expectativas numéricas de sua suíte histórica.

A versão com armaduras usa as camadas de couro, ferro, ouro e diamante
de `docs/referencias/misc.zip` (`vfx/models/armor/`). Cada peça é uma
malha separada, presa ao mesmo nó animado do corpo correspondente. O modelo
equipado conserva a skin base. A tabela do Zombie associa os estágios
temáticos a peças das quatro famílias disponíveis. Os estágios de espada
continuam alterando o ataque pelo catálogo. A espada ainda não tem malha.

Para regenerar: `python tools/build_minecraft_armor.py`.

A aparência do Steve completa ferro no nível 50, recebe o conjunto de ouro no
nível 55 e inicia as peças de diamante no 60. O Zombie começa a equipar couro
no 11, completa couro no 16, veste ferro no 21, ouro no 26 e diamante a partir
do 31. Os níveis, bônus e armas da tabela de combate permanecem os mesmos.
As duas camadas de couro vêm dos anexos preservados em
`docs/referencias/minecraft/`, com sua cor original.
