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
