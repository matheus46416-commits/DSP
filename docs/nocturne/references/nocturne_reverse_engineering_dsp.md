# SMT III Nocturne --- Resultados da engenharia reversa aplicáveis ao DSP

## 1. Finalidade e limites

Este documento consolida os resultados registrados nas conversas e nos relatórios de desenvolvimento até 21/12/2026. Não constitui uma nova auditoria dos arquivos locais: o módulo C++20, os catálogos e os relatórios originais não foram disponibilizados integralmente nesta sessão. Os números abaixo são resultados anteriormente reportados, não medições repetidas agora.

Objetivo: implementar no DSP uma aproximação funcional e testável do combate de Nocturne. Não continuar a engenharia reversa. Usar os documentos Markdown de extraInfo como referência principal para atributos, habilidades, experiência, afinidades, encontros e balanceamento; aproveitar a engenharia reversa sobretudo para decisões da IA. Não tratar lacunas como fatos confirmados.

## 2. Arquitetura descoberta

O sistema de IA é híbrido. O ponto de decisão identificado é `CheckAction_NON`:

-   `scriptid == 0`: seleção baseada em tabelas NON.
-   `scriptid != 0`: execução de comportamento AISCR.
-   Determinados estados alterados podem encaminhar a decisão para a rota BAD. A precedência completa e todas as condições de encaminhamento não estão confirmadas neste resumo.

O DSP pode representar essas três rotas em uma interface de decisão comum. Separar escolha de ação, validação de ação, escolha de alvo e resolução do combate. Não fazer a IA alterar diretamente HP, SP, animações ou persistência fora do motor de combate.

## 3. Rota NON

Comportamento reportado: avaliar pares de condição/ações na ordem original, selecionar o primeiro par válido, sortear uma ação segundo seus pesos e, se rejeitada, repetir o sorteio excluindo a posição rejeitada. A seleção de alvos também foi estudada e parcialmente implementada.

Pseudocódigo conceitual (não é tradução literal do jogo):

``` text
selecionar primeiro par cuja condição seja satisfeita
obter candidatos e pesos desse par
sortear candidato conforme os pesos
se candidato inválido, excluir sua posição e repetir
se candidato válido, devolver ação e alvo segundo a regra correspondente
se esgotar candidatos, aplicar fallback explicitamente definido para o DSP
```

Não substituir o primeiro par válido por uma mistura de todos os pares válidos. Não confundir pesos relativos com percentuais absolutos. Não pressupor que duas posições com a mesma habilidade sejam uma única entrada. A política exata quando não há par válido ou quando todos os candidatos falham não está estabelecida neste resumo. Consultar o módulo existente, se disponível; caso contrário, documentar fallback próprio.

### Testes necessários

-   Ordem de condições, incluindo duas condições simultaneamente verdadeiras.
-   Distribuição de pesos com sementes fixas e amostra estatística suficiente.
-   Rejeição por custo ou alvo inválido, exclusão da posição e novo sorteio.
-   Candidatos repetidos, pesos nulos e lista esgotada.
-   Seleção de alvo, aliados derrotados e ausência de alvo válido.
-   Reprodutibilidade da decisão e ausência de loops infinitos.

## 4. Condições e seletores identificados

A classe `nbAi` e as funções abaixo foram identificadas em relatórios anteriores. Os nomes são indícios da finalidade; não representam contratos de assinatura, limiares ou semântica integralmente verificados.

  Símbolo                                Finalidade indicada
  -------------------------------------- ----------------------------------------------
  `Chk_MYHP/MP`                          Consultas ao HP/MP do próprio agente
  `Chk_FRHP`                             Consulta ao HP de aliados
  `Chk_ENCNT`                            Consulta à quantidade de adversários
  `Chk_ENBAD`                            Consulta a estados alterados dos adversários
  `Chk_TURN`                             Consulta ao turno
  `ChkCost`                              Verificação de custo
  `Sel_LIFEMIN`                          Seleção associada ao menor HP/vida
  `Sel_LVMIN`                            Seleção associada ao menor nível
  `Sel_RND`                              Seleção aleatória
  `datDevilAI.Get` / `datDevilAIChk_s`   Acesso a dados/tabelas de IA

Não inferir se HP é absoluto ou percentual, como empates são resolvidos, quais unidades entram em cada consulta ou se a contagem inclui mortos. Obter esses detalhes do código já produzido, se fornecido. No DSP, manter seletores explícitos e testáveis.

## 5. AISCR: comportamentos especiais

Foi produzido um módulo C++20 independente, com catálogos JSON e tradução inicial de 14 procedimentos AISCR. Uma etapa posterior ampliou a cobertura de execução e incluiu aberturas, mudanças de fase e escolhas de habilidades de quatro chefes nos dois bancos AISCR:

-   Baal Avatar
-   Ahriman
-   Noah
-   Kagutsuchi

Esses quatro comportamentos são parciais, não reproduções integralmente certificadas. Os relatórios disponíveis nesta conversa não contêm as sequências completas, limiares exatos de HP, pesos, IDs ou o código traduzido. Não inventá-los. Para reaproveitar o trabalho executável, fornecer os arquivos do módulo e os respectivos catálogos/testes, ou implementar aproximações com base nos guias Markdown.

A varredura também revelou e corrigiu um erro no comportamento de Lachesis quando Atropos está ausente. A correção específica não está reproduzida aqui. Criar testes com Atropos presente, ausente e derrotada, sem presumir que esses estados sejam equivalentes no jogo original.

### Testes de chefes

Para cada chefe, registrar abertura, condições de mudança de fase, habilidades permitidas, alvos, reações a modificadores, invocações e fallback. Testar valores imediatamente abaixo, iguais e acima de limiares quando estes forem conhecidos; testar transições sem repetição indevida, custo insuficiente, ausência de subordinados e persistência do estado da batalha. Usar o guia solo Hard como observação complementar, não como prova de comportamento universal.

## 6. Rota BAD, alvos e afinidades

A etapa 2 reportou implementação da rota BAD, regras de alvo, consulta de afinidades e diagnóstico opcional no módulo independente. Não estão disponíveis neste resumo as tabelas completas de estados, probabilidades, precedência ou regras especiais de alvo.

No DSP, integrar a rota de estados alterados ao motor de efeitos e à validação de ações. Testar aplicação, recuperação, mudança de rota e interações com habilidades, sem atribuir automaticamente a todos os inimigos conhecimento perfeito das afinidades adversárias. A existência de uma consulta de afinidade não demonstra que todos os perfis a utilizem.

## 7. Resultados quantitativos reportados

  ----------------------------------------------------------------------------------------------
  Indicador                                                                            Resultado
  ----------------------------------------------------- ----------------------------------------
  Fichas/perfis catalogados em JSON                                                          412

  Procedimentos AISCR inicialmente traduzidos                                                 14

  Entradas de procedimento exercitadas posteriormente                                        287

  Cenários sintéticos                                                                      4.018

  Instruções catalogadas alcançadas                              21.621 de 53.522 (aprox. 40,4%)

  Vínculos de encontros com chefes confirmados                           58 de 67 (aprox. 86,6%)

  Vínculos com variantes pendentes                                                             9

  Aparições de chefes na branch investigada                                   67, de 63 espécies

  Testes CTest do módulo independente                               2 de 2, GCC e Clang em Linux
  ----------------------------------------------------------------------------------------------

A meta anterior de 69 chefes não foi confirmada. Não confundir aparições com espécies. Não confundir procedimentos exercitados com procedimentos integralmente traduzidos, nem cobertura de instruções com fidelidade comportamental. Os testes sintéticos não equivalem a comparação sistemática com partidas reais. O DSP permaneceu intacto durante a etapa 2; a integração ainda não foi demonstrada. Não há validação Windows desse módulo registrada aqui.

## 8. Outros resultados técnicos e sua prioridade

O ambiente local reportado é `~/extHD/smt3-work/`, com `SMTIII/` (originais), `out/` (extrações/análises), `tools/` (ferramentas). Foi utilizado Docker com imagem .NET SDK 8.0 e montagens `/game:ro`, `/out`, `/tools`. Isso é contexto histórico, não requisito para implementar o DSP.

Foram identificados arquivos de scripts em `dds3data/battle/script/*.bmd`, formatos FLW0/MSG1 e ferramentas de inspeção como AssetRipper e Ghidra. Um inventário anterior reportou 16 classes, 1.162 registros, 1.129 endereços e 866 funções descompiladas, com 263 pendentes. Esses números não comprovam a semântica das funções. Não prosseguir com descompilação ou parsers.

Também houve inventário de recursos visuais: 303 BED (302 BED300 e 1 BED100), 161 D3P, 25 PCF, 14 PB, 12 P2A e 80 TGA. O efeito Agi foi associado a `agi01.bed`, `FIREBALL01.PB`, `AGSPHC1.D3P`, anéis, partículas e texturas. Isso não estabelece uma reconstrução completa dos efeitos. Como o escopo atual é combate e progressão, preservar os efeitos e animações existentes do DSP; não importar recursos originais nem exigir os arquivos binários do jogo.

## 9. Integração incremental recomendada

1.  Consolidar os Markdown de referência e registrar origem, versão, divergências e aproximações.
2.  Auditar o código e os testes atuais do DSP, registrar commit e baseline.
3.  Implementar atributos, experiência, fórmulas de combate, afinidades, modificadores, estados e habilidades antes da nova IA.
4.  Revisar fichas normais e variantes de chefes; adaptar personagens crossover sem copiar indiscriminadamente atributos de chefes para aliados.
5.  Implementar encontros por nível do Demi-Fiend e persistência do compêndio. Não adaptar encontros à composição da equipe. Não exigir fusão ou Magatamas.
6.  Integrar NON, BAD e seletores através de uma interface testável. Aproveitar o módulo existente somente após verificar sua compatibilidade.
7.  Integrar AISCR parcial e comportamentos especiais com base nos guias; manter estado por encontro e não por espécie global.
8.  Simular batalhas e campanhas completas, balancear, validar regressões, renderização e desempenho.

Em cada fase, entregar patch ou arquivos completos, testes e comandos de validação local. Não declarar aprovação antes de receber resultados. Preservar a base compartilhada Linux/Windows e registrar plataformas não testadas. Manter ROADMAP.md, PROGRESS.md, MECHANICS.md, SOURCES.md, DECISIONS.md e TEST_PLAN.md atualizados. Não reabrir engenharia reversa para resolver lacunas.

## 10. O que os resultados não resolvem

Não há neste resumo fórmulas originais verificadas de EXP, dano, precisão, evasão, críticos, multiplicadores de buffs ou probabilidades de estados. Os guias Markdown são a referência principal para esses assuntos. Não há matriz completa de pesos NON, regras de alvo, IDs de chefes ou scripts AISCR reproduzida aqui. Para fidelidade maior, anexar os artefatos já produzidos, sem nova investigação do jogo. Se indisponíveis, usar aproximações documentadas e testáveis.

## 11. Arquivos a fornecer ao ChatGPT no navegador

-   Este Markdown e os demais guias de `extraInfo/`.
-   ZIP do código-fonte atualizado do DSP, incluindo CMake, testes, scripts e JSONs relevantes; excluir builds e recursos pesados inicialmente.
-   Opcional, mas recomendado para a fase de IA: código C++20 independente já produzido, catálogos JSON NON/AISCR/BAD, matrizes de chefes, relatórios de cobertura e testes existentes. Os caminhos exatos desses artefatos não foram verificados nesta sessão.
-   Commit inicial e relatório da suíte atual.

O navegador não recebe automaticamente acesso a `~/extHD/smt3-work/`. Anexar os arquivos ao novo chat ou disponibilizá-los por uma integração de arquivos acessível. Não presumir que o outro chat tenha acesso às conversas, anexos ou diretórios locais anteriores. O presente resumo é suficiente para orientar a arquitetura e o roadmap, mas não substitui os dados executáveis específicos de cada perfil de IA.
