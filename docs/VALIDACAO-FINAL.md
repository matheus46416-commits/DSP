# Fase 8.10 — candidato à validação final

Base: Fase 8.9, aprovada na CI segundo o usuário. Nenhuma alteração na lógica de produção ou no catálogo. Os testes existentes cobrem núcleo, regras, persistência, renderização, políticas, integridade e temporização. A nova verificação Linux executa o pacote, altera temporariamente a descrição de Pixie, reinicia e verifica a restauração de JackFrost2D com dados isolados. Não mede desempenho de GPU nem certifica todos os frames.

## Distribuição

Execute o workflow manual com a release fase-8-10-2. Baixe os artifacts portáteis apenas após aprovação. Linux usa Debug; Windows distribui Release para evitar dependência do CRT Debug. Os testes Windows continuam em Debug. São pacotes, não instaladores. Linux: Ubuntu 24.04 x64 como base, X11 e driver OpenGL 3.3; não é ABI universal. Windows: x64, Qt/MSVC, driver OpenGL. Extraia tudo; não mova apenas o executável. Encerre versões antigas antes de abrir.

## Validação manual

Use uma pasta de dados de teste (DSP_DATA_DIR), não seu perfil habitual. Desative ações externas do desktop com `config set allowDesktopActions false`. Comandos no prompt DSP:

- `list`, `summon JackFrost`, `summon JackFrost2D`, `summon Pixie`, `summon Sonic`, `list-active`.
- Use IDs de instância retornados: `attack ID`, `hurt ID`, `victory ID`, `exorcise ID`. Observe escala, transparência, orientação, textura, nome e arraste.
- `battle ID_A ID_B auto`, `battle status`, `battle stop`. Observe efeitos, HUD, resultados e orientação. Teste também dois times e clique em um resultado.
- `config set restore true`, `quit`, reinicie e compare `list-active`. Chefes bloqueados devem ser testados apenas quando disponíveis; não são falhas de catálogo.
- Com DSP encerrado, copie `catalog/characters/Pixie.json` para fora do pacote; altere somente `description`, reinicie, execute `info Pixie`, confira o valor, encerre e restaure o original. Não execute auditoria de baseline sobre catálogo intencionalmente editado.
- Observe 30 minutos com personagens ativos. Registre memória no monitor de processos no início e no fim; crescimento isolado não comprova vazamento. Repita em Windows e Linux.

Registre SO, GPU, personagem, ação, esperado, observado e captura se houver falha. A aprovação automatizada não substitui esta etapa. Consulte personagens-json.md para configuração de habilidades, sprites e regras. As particularidades de alguns personagens ainda residem em C++; não se declara centralização absoluta.

## Correção 8.10.1
Windows: staging sem scanner genérico de DLLs, seguido de windeployqt e DLLs do build vcpkg. Linux: GL do host, qt.conf, Xvfb 24 bits e logs persistentes em portable-smoke-logs. A causa exata da falha Linux ainda depende do daemon.log.

## Correção 8.10.2
Configurações parciais não devem inserir interactionLimit nulo durante a leitura. Usa-se QJsonObject::value para consulta sem mutação; valores explicitamente inválidos continuam rejeitados. O teste core cobre o JSON exato do smoke portátil. O diagnóstico de tipo inclui a chave. Empacotamento e smoke permanecem obrigatórios.

Atualização posterior: JackFrost2D foi retirado do catálogo e dos recursos de produção. O teste de persistência portátil passou a usar Imp, mantendo a cobertura de um personagem 2D.
