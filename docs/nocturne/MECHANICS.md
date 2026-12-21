# Mecânicas-alvo e especificação pendente

Este documento organiza o que precisa ser especificado. Não afirma números não demonstrados pelas fontes.

## Progressão
- XP por combate para protagonista e demônios.
- Curva de nível e requisitos para o próximo nível.
- Aprendizado de habilidades e substituição quando não há espaço.
- Relação entre nível do protagonista, XP recebido e elegibilidade de encontros.

## Ações de batalha
- Categorias (física, magia elemental, cura, suporte, estados, etc.).
- Custo de HP/MP, seleção de alvo, acerto, dano, crítico e efeitos secundários.
- Afinidades por elemento: vulnerabilidade, resistência, anulação, reflexão e absorção.
- Ordem de resolução e consequências sobre economia de turnos.

## Press Turn
- Estado inicial por lado, gasto por ação e transições por acerto, fraqueza/crítico, erro, bloqueio e anulação.
- Casos de múltiplos alvos e ataques de acerto variável.
- Regras de término de turno e limites de repetição.

## Buffs, debuffs e estados
- Estágios e limites de ataque, defesa, precisão e evasão.
- Duração e decaimento, empilhamento, remoção e efeitos de morte/troca.
- Estados alterados e compatibilidade com afinidades.

## IA
- Separar seleção de ação, validação, alvo e resolução.
- NON: ordem das condições, pesos, rejeição e fallback.
- AISCR: procedimentos cobertos, variáveis necessárias e rota alternativa.
- Estado atual do relatório de engenharia reversa em [references](references/nocturne_reverse_engineering_dsp.md); os pontos explicitamente não confirmados não são requisitos.

## Encontros
- Tabelas/bandas de nível por região ou fase, grupos possíveis e pesos.
- Restrições para evitar inimigos incompatíveis com o nível atual.
- Decisões específicas do DSP quando a fonte só descreve encontros do jogo original.
