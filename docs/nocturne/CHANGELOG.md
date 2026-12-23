# Changelog da reconstrução

## Fases corretivas A–C — 2026-12-23

- Registrada a rastreabilidade dos requisitos e das fontes existentes.
- Removidos do catálogo e de suas referências os 15 personagens selecionados; assets exclusivos correspondentes saíram do pacote. Mosquito passou a ser uma ficha auxiliar fora do elenco de combate.
- Adicionadas etapas lógicas de campanha baseadas na ordem de regiões do guia, persistidas em checkpoints e migradas para saves/checkpoints antigos.
- Build Linux passou; CTest integral passou 77/77, sem skips ou omissões. Roster ativo: 250/250 aprovados.
- Windows não testado.

## Correção de remoção B — arena obsoleta

- Removida a imagem de arena exclusiva do Mewtwo, que ficou fora do primeiro commit por não estar sob `models/` ou `catalog/`.

## Fase D — perfis crossover (concluída no Linux)

- Classificados 55 perfis sem `nocturneSource`: 49 encontros crossover nas etapas 1–7, cinco bosses em gate próprio e Alice ambígua fora dos encontros comuns. Loader valida cobertura; a auditoria detalha atributos, skills de nível-base e affinities por perfil.
- Build completo passou; CTest integral 78/78 em 2.587,24 s; roster 250/250 em 1.751,66 s. A falha de visão inicial foi reproduzida como obstrução do dock, isolado e integral passaram com painel temporariamente oculto; configuração original restaurada. Nenhum teste existente alterado.
- Fase E iniciada: revisar XP e crescimento usando as referências já presentes.

## Fase E — XP e crescimento (concluída no Linux)

- Regras de XP substituídas por limiares de diferença de nível documentados no ENC (10/13 e 5/9); removidos o fator linear sem fonte e o ×5 de chefe.
- Demônios agora usam a razão aproximada por nível-base do guia e recebem um ponto por nível via roda DSP determinística; o Demi-Fiend mantém seu ciclo de pontos. HP/SP permanecem identificados como aproximação DSP.
- Watchful concede metade da reward à reserva owned viva. `playerOwned` é persistido e inimigos são marcados ao iniciar batalha.
- Primeiro CTest integral executou 78 (71 passaram, 7 falharam por fixture sintético abaixo do limiar de XP; roster test passou em 1764,94 s). Os sete fixtures receberam apenas XP parcial preparatório, sem mudar assertions, e passaram 7/7 no recorte.
- Build completo passou; CTest integral repetido sem filtros: 78/78, 0 falhas/omissões, 2612,41 s. `Roster rendering: 250/250 passed`, 1785,53 s; catálogo ativo 250/250 entre 251 IDs únicos. Fase F iniciada pelo inventário de passivas pós-remoção.
