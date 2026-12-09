# Importação Nocturne

A fonte `catalog/nocturne-source.json` contém 231 modelos identificados por ID interno; Lucifer (0x158) foi excluído. O importador lê o ZIP fornecido pelo usuário, sem baixar modelos. Não altera o motor gráfico.

```bash
python3 tools/import_nocturne.py /caminho/Demons.zip
python3 tools/import_nocturne.py /caminho/Demons.zip --apply
python3 tools/audit_characters.py
```

As entradas existentes são substituídas pelo mesmo ID (evita duplicatas e preserva vínculos de interação). Shadow do Sonic não é o Shadow de SMT. JackFrost2D sai do catálogo ativo e do baseline; seus arquivos de sprite permanecem para os testes históricos. Os três GLBs já validados mantêm tamanho e configurações especiais, exceto vitória b0f quando existente. As variantes recebem identificador próprio. Falta de clipe: usa nome sufixado inequívoco; quando falta b03 e existe b04, usa b04 como fallback; demais ações sem clipe recorrem ao idle do motor. Shiki-Ouji possui um idle de pose única e recebe uma cópia com duas chaves iguais, sem alterar a pose.

Dados de níveis, atributos e aprendizado vêm do compêndio comunitário e dos dumps de Nocturne HD. Chefes e modelos auxiliares não têm progressão recrutável oficial; as tabelas internas são explicitamente identificadas como tal. A ficha existente do protagonista é preservada. Lore é uma síntese original em português, não tradução literal do texto protegido. Habilidades que o motor ainda não sabe executar são mantidas como não selecionáveis e assinaladas no relatório; efeitos, escalas de poder e progressão de atributos são aproximações do DSP, não emulação integral de Nocturne.

A importação não implica validação visual. Os dois modelos de Ahriman podem exceder o limite atual de 159 entradas utilizáveis da paleta. Valide os modelos, o arraste e o desempenho antes de considerar o lote aprovado. Faça backup dos dados de jogo e do catálogo antes de aplicar. A importação não altera o histórico Git automaticamente; publique os novos arquivos localmente após validação.
