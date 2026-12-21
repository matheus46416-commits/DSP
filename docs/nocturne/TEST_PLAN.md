# Plano de testes

## Regras gerais
- Antes das mudanças, executar e registrar baseline relevante.
- RNG deve aceitar semente/fornecedor controlado nos testes de lógica.
- Cobrir limites e transições, não somente cenários felizes.
- Cada fase adiciona testes unitários e de integração pertinentes e executa regressões afetadas.
- Testes visuais/apresentação não substituem testes de regras determinísticas.
- O resultado precisa incluir comando, plataforma/build, quantidade e falhas. Não declarar testes passados sem saída observada.

## Matriz inicial

| Área | Casos mínimos | Tipo |
|---|---|---|
| XP/níveis | abaixo/no/acima do limiar; múltiplos níveis; grupo ativo/inativo; persistência | unitário + integração |
| Dano/afinidade | cada afinidade por tipo de habilidade; crítico; limite HP/MP; alvo inválido | unitário |
| Press Turn | ganho/perda de ação por resultado; área/múltiplos alvos; fim de turno | unitário + tabela |
| Buffs/debuffs/estados | limites; acumulação; limpeza; duração; KO/troca | unitário + integração |
| IA NON | primeira condição válida; pesos; candidato rejeitado; nenhum candidato; fallback | determinístico |
| AISCR | procedimento coberto, entradas limítrofes, alvo, fallback e regressão | sintético/diferencial |
| Encontros | bandas de nível; grupos; pesos; semente fixa; ausência de candidato elegível | determinístico + distribuição |
| Saves | leitura de formato anterior; gravação/releitura; campos novos | integração |
| Suite geral | testes CTest pertinentes e suíte completa | regressão |

## Critério de conclusão por fase
Todos os testes novos e regressões relevantes passam, ou cada falha remanescente tem causa e decisão documentadas. Atualizar PROGRESS com saída real e DECISIONS com mudanças de regra.
