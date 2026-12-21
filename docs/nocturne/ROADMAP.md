# Roadmap definitivo — combate e progressão

Escopo fechado a partir do brief do usuário e do inventário estático do branch. As fases são incrementais; uma fase só fecha após código, testes e resultado local registrados. A ordem trata dados/persistência antes de fórmulas e integração de campanha depois delas.

## Fase 0 — Inventário, baseline e plano
**Estado:** documentação de planejamento iniciada; baseline executável ainda precisa ser rodado no checkout local.  
1. Conferir branch/HEAD e listar subsistemas, arquivos, testes e formatos JSON/save.  
2. Rodar baseline CTest completo e registrar plataforma, build, comandos e falhas, sem atribuir falhas a este projeto sem evidência.  
3. Consolidar dados das referências sem republicar guias protegidos; classificar confirmado, guia, comunidade, aproximação e decisão DSP.  
4. Atualizar este roadmap com lacunas identificadas em código.  
**Saída/aceitação:** mapa de código verificado, baseline reproduzível e lista de lacunas priorizada. Nenhuma mecânica alterada.

## Fase 1 — Modelo de dados e especificação rastreável
1. Auditar schema real de `catalog/demons.json`, `skillDetails`, afinidades, níveis mínimos/desbloqueios e definições de chefes.
2. Definir representação para atributos, nível, XP acumulada/recompensa, habilidades, status e regra de afinidade sem duplicar dados da espécie na instância sem necessidade.
3. Definir migração e compatibilidade do save, limites/validação JSON e defaults.
4. Registrar regra e origem em MECHANICS/SOURCES/DECISIONS.
**Testes:** parse/validação, valores ausentes/inválidos, round-trip, migração de saves e catálogo.
**Aceitação:** schemas e regras escritos antes da implementação e compatíveis com formatos atuais identificados.

## Fase 2 — Auditoria e abstração de combate
1. Mapear `TeamBattleController` e fluxo do `Service::startBattle/advanceBattle`, ações, alvo, turno, conclusão e apresentação.
2. Separar o que é regra de gameplay da orquestração/UI; preservar integração atual.
3. Criar baseline de cenários de batalha reproduzíveis e RNG controlável nas interfaces necessárias.
**Testes:** regressão de batalha, cancelamento, resultado, alvo, ordem de ações, apresentação.
**Aceitação:** pontos de extensão claros; nenhum turno substituído ainda.

## Fase 3 — Atributos e progressão por XP
1. Especificar curva e XP por inimigo/diferença de nível com evidência ou decisão DSP.
2. Implementar ganho de XP para cada integrante elegível e progressão independente, múltiplos níveis, atributos e unlocks.
3. Definir tratamento de inativos e não exigir fusão/Magatama.
4. Remover concessão automática de nível na vitória mantendo efeitos de vitória/apresentação.
**Arquivos prováveis verificados:** `src/Core.h`, `src/Core.cpp`, `src/ServiceCombat.cpp`, `src/ServiceBattlePresentation.cpp`, `src/ServicePersistence.cpp`, catálogo e testes de progressão/persistência.
**Testes:** antes/no/depois do limiar, vários níveis, limites, XP ativa/inativa, unlock, save/load e regra antiga removida.
**Aceitação:** progressão totalmente derivada de XP e save round-trip.

## Fase 4 — Motor matemático
Implementar por camadas os custos, seleção de alvo, precisão/evasão, dano físico/mágico/HP/proporcional, crítico, variação, multi-hit e cura. Declarar ordem de arredondamento e caps. Cobrir passivas, contra-ataque, Focus e Pierce depois dos cálculos básicos.
**Testes:** fórmulas determinísticas e limites; custo insuficiente; alvo um/todos/aleatório; seed fixa; combinações de efeitos.
**Aceitação:** cada fórmula rastreada, determinística sob RNG injetado e independente da UI.

## Fase 5 — Afinidades
Resolver uma matriz de prioridade entre fraqueza, resistência, imunidade, repelir, absorver e Almighty, junto com passivas. Não alterar turnos sem registrar dependência.
**Testes:** matriz categoria de habilidade × afinidade × passiva; dano/recuperação/reflexão e interação com vários alvos.
**Aceitação:** resultado de cada célula documentado e coberto.

## Fase 6 — Buffs, debuffs e estados
Adicionar estágios/limites/multiplicadores, acumulação, duração, limpeza e efeitos em batalha; depois status (poison, panic, charm, bind, mute, sleep, shock, freeze e outros confirmados). Revisar itens que aplicam stats.
**Testes:** limites, expiração, Dekaja/Dekunda, imunidade, recuperação, ação impedida, morte, troca e persistência quando pertinente.
**Aceitação:** transições fechadas sem duração implícita nem regressão de item.

## Fase 7 — Habilidades e catálogo
Auditar cada entrada de `skillDetails` e as rotas de VFX em `vfx/attacks/index.json` e `routes.json`. Normalizar metadados somente quando necessário; preservar IDs/animações; não exigir Magatama.
**Testes:** schema, custo/efeito/alvo, rotas existentes, unlocks por nível e regressão de animações.
**Aceitação:** toda habilidade de batalha tem definição válida, ou exceção explícita e testada.

## Fase 8 — Elenco Nocturne
Revisar stats, nível, afinidades, skills iniciais/unlocks de aliados e inimigos; distinguir formas, chefes e aparições. Fazer pequenos lotes e validar catálogo.
**Testes:** auditoria automática do catálogo, casos de chefes e aliados, atributos efetivos, progressão e skills.
**Aceitação:** nenhuma ficha contraditória sem decisão registrada.

## Fase 9 — Crossovers
Mapear equivalentes de balanceamento, converter ao schema comum e preservar identidade/animações. Sem nível ou dano arbitrariamente inflado.
**Testes:** catálogo completo, paridade de schema, perfis de combate e cenário conjunto.
**Aceitação:** regras comuns aplicadas e exceções justificadas por personagem.

## Fase 10 — Encontros por nível e campanha
Construir elegibilidade por nível do Demi-Fiend, força individual/coletiva, tamanho do grupo e progressão; chefes ficam em fluxo próprio. Não adaptar à composição do jogador e não suprimir resistências inconvenientes.
**Testes:** fronteiras de nível, todos os grupos elegíveis, pesos com seed, nenhum candidato e fallback explícito, ordem de chefes e simulações de campanha.
**Aceitação:** sem encontro desproporcional por erro de seleção; risco de equipe inadequada continua sendo escolha do jogador.

## Fase 11 — Compêndio, disponibilidade e persistência
Invocar apenas desbloqueados, vivos e disponíveis; morte/derrota bloqueia até reviver. Evitar softlock com recuperação explícita que não burle o estado. Sem fusão.
**Testes:** disponibilidade, vida/morte, reviver, transições, reinício e saves antigos/novos.
**Aceitação:** sem duplicar/perder progresso ou bloquear permanentemente campanha.

## Fase 12 — IA comum
Aplicar NON conhecido a interface de decisão isolada: condição, primeiro par elegível, pesos, rejeição, alvo e fallback DSP documentado. Preservar imperfeição comportamental.
**Testes:** RNG fixo, pesos, condição prioritária, candidato recusado, status/afinidade/SP e fallback.
**Aceitação:** decisões reprodutíveis e alinhadas ao material disponível.

## Fase 13 — IA de chefes
Implementar aberturas/fases/condições/seleção de alvo apenas onde os dados bastem, usando resultados AISCR existentes. Não decodificar procedimentos novos; aproximar e marcar lacunas.
**Testes:** matriz por chefe/fase, HP limiar, buffs/debuffs, subordinados, alvo, fallback e regressão.
**Aceitação:** cada comportamento classificado por confiança; nenhuma cobertura alegada além da testada.

## Fase 14 — Balanceamento e simulação
Simular progressão e campanha de ponta a ponta, medir taxa de vitória, duração, recursos e desbloqueios; ajustar decisões próprias documentadas.
**Testes:** seeds múltiplas fixas, cenários extremos, regressão e campanha zerável.
**Aceitação:** critérios numéricos de balanceamento definidos após baseline; sem favorecer ocultamente o jogador.

## Fase 15 — Aceitação multiplataforma
Executar suite total Linux/Windows disponível, testes manuais visuais, regressões de conteúdo/save e desempenho. Registrar plataforma não testada sem alegar compatibilidade.
**Aceitação:** checklist de requisitos pass/fail/parcial, sem falhas inexplicadas, documentação atualizada.

## Dependências e portão comum
Ordem: F0 → F1/F2 → F3 → F4 → F5/F6 → F7 → F8/F9 → F10/F11 → F12/F13 → F14 → F15. Afinidades/status alimentam decisões de IA; progressão precisa de schema/save antes de integração. Cada fase exige especificação, testes adicionados, execução local pelo usuário, análise de logs e atualização de PROGRESS/SOURCES/DECISIONS. A IA nunca declara build/teste executado sem tê-lo executado.
