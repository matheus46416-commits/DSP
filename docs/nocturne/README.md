# Reconstrução de combate inspirada em SMT III: Nocturne

Esta documentação orienta a adaptação incremental e testável das mecânicas de batalha ao DSP. O código do DSP continua sendo a fonte da verdade sobre o comportamento atual; esta pasta registra objetivos, evidências, decisões e validação.

## Estado inicial

- Branch de trabalho: `shared-desktop-renderer`.
- Commit consultado: `a664460d818b631acefbf418fe605953053e6ca4`.
- Fase: inventário de referências e planejamento; nenhuma mecânica foi alterada nesta fase.
- Referências completas de terceiros não são armazenadas aqui sem licença expressa. Os originais permanecem com o usuário.

## Navegação

- [Roadmap](ROADMAP.md): fases e dependências.
- [Progresso](PROGRESS.md): estado atual, validações e próximos passos.
- [Mecânicas](MECHANICS.md): regras-alvo e pontos que precisam de especificação.
- [Fontes](SOURCES.md): evidência por mecânica e limites de confiança.
- [Decisões](DECISIONS.md): decisões de escopo e arquitetura.
- [Plano de testes](TEST_PLAN.md): critérios de validação por fase.
- [Relatório de engenharia reversa](references/nocturne_reverse_engineering_dsp.md): achados prévios sobre IA, com incertezas explicitadas.

## Como retomar em outra sessão

Ler nesta ordem: este README, ROADMAP, PROGRESS, DECISIONS; depois ler somente as fontes relevantes à fase indicada e os arquivos do código envolvidos. Não reler todas as referências a cada sessão.

## Limites

O objetivo é uma adaptação própria para o DSP, não uma reprodução byte a byte do jogo. Números ou regras sem fonte verificável ficam marcados como hipótese/decisão de design. O usuário executa builds e testes locais, e confirma publicação quando aplicável.
