# Importação Nocturne

A fonte `catalog/nocturne-source.json` contém 231 modelos identificados por ID interno; Lucifer (0x158) foi excluído. O importador lê o ZIP fornecido pelo usuário, sem baixar modelos. Não altera o motor gráfico.

```bash
python3 tools/import_nocturne.py /caminho/Demons.zip
python3 tools/import_nocturne.py /caminho/Demons.zip --apply
python3 tools/audit_characters.py
```

As entradas existentes são substituídas pelo mesmo ID (evita duplicatas e preserva vínculos de interação). Shadow do Sonic não é o Shadow de SMT. JackFrost2D sai do catálogo ativo e do baseline. Os sprites antigos de SMT II, Chernobog e Sandman foram removidos; Alice permanece. Os fixtures de lógica conservam seus IDs e atributos históricos, mas utilizam o sprite de Imp como recurso genérico quando necessário. Os três GLBs já validados mantêm tamanho e configurações especiais, exceto vitória b0f quando existente. As variantes recebem identificador próprio. Falta de clipe: usa nome sufixado inequívoco; quando falta b03 e existe b04, usa b04 como fallback; demais ações sem clipe recorrem ao idle do motor. Shiki-Ouji possui um idle de pose única e recebe uma cópia com duas chaves iguais, sem alterar a pose.

Dados de níveis, atributos e aprendizado vêm do compêndio comunitário e dos dumps de Nocturne HD. Chefes e modelos auxiliares não têm progressão recrutável oficial; as tabelas internas são explicitamente identificadas como tal. A ficha existente do protagonista é preservada. Lore é uma síntese original em português, não tradução literal do texto protegido. Habilidades que o motor ainda não sabe executar são mantidas como não selecionáveis e assinaladas no relatório; efeitos, escalas de poder e progressão de atributos são aproximações do DSP, não emulação integral de Nocturne.

A importação não implica validação visual. Os dois modelos de Ahriman podem exceder o limite atual de 159 entradas utilizáveis da paleta. Valide os modelos, o arraste e o desempenho antes de considerar o lote aprovado. Faça backup dos dados de jogo e do catálogo antes de aplicar. A importação não altera o histórico Git automaticamente; publique os novos arquivos localmente após validação.


## Revisão do catálogo canônico e enquadramento

Para uma instalação que já importou os 231 GLBs, execute `python3 tools/update_nocturne_roster.py` para simular e `python3 tools/update_nocturne_roster.py --apply` para migrar. São 202 identidades; 29 versões repetidas são removidas, as identidades únicas sem entrada primária são renomeadas e Lucifer e Jack Frost 2D continuam ausentes. O manifesto é atualizado apenas para a mudança intencional do catálogo. Os tamanhos existentes são preservados, exceto Pixie e High Pixie (renderSize 1.25). Demi-Fiend inicia no nível 1, com distribuição automática de pontos, e desbloqueios Focus 23, War Cry 24, Deadly Fury 65, Freikugel 80. O motor utiliza a envoltória de poses GLB para calcular espaço transparente, com limite defensivo de 768 pixels de cada lado; um ajuste durante a execução amplia a caixa se houver nova excursão. A escala lógica e posição do personagem não mudam. Cabeça/pés anatômicos são preferidos para o HUD; modelos antigos ou sem marcadores têm âncoras de fallback. A validação visual em todos os modelos e em Windows ainda é necessária.
