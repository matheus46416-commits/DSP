# DSP 0.5.0

1. Extraia todo o pacote. Abra DSP.exe no Windows ou DSP no Linux X11. O terminal interativo abre somente pelo menu da bandeja.
2. Clique com o botão direito na bolinha do DSP na bandeja e escolha **Abrir painel**. No Windows, procure a bolinha na seta de ícones ocultos se ela não estiver visível. No painel, abra **Catálogo**, busque um personagem e clique em **Invocar**. A batalha de abertura usa até oito vagas. Se todas estiverem ocupadas, aguarde uma vaga.
3. Em **Ativos**, selecione um demônio e clique em **Time A** ou **Time B**. Quando ambos tiverem pelo menos um demônio, clique em **Batalhar**.
4. Para controlar um personagem, escolha **Tática → Controle manual** no menu de contexto dele fora do combate. Quando chegar a vez dele, use **Escolher movimento** e selecione o alvo da lista.
5. Abra **Última batalha** para rever o resumo e os dados de cada combatente da sessão.

Na bandeja, use **Abrir painel**, **Abrir terminal**, **Pausar todos**, **Ocultar demônios** ou **Encerrar DSP**. O menu de contexto de um demônio também pode reabrir o painel. **Ocultar demônios** afeta a exibição. **Pausar todos** interrompe a simulação.

Por padrão, a explosão do Creeper minimiza a janela ativa no Windows e no Linux X11 com um gerenciador de janelas que ofereça suporte. Desmarque **Interações dos demônios** no painel para impedir a explosão e cancelar qualquer preparação em curso. A preferência também vale para futuras interações personalizadas com o sistema. A escolha é salva na configuração.

## Mudanças em 0.5.0

- Painel com catálogo pesquisável, invocação, montagem de times e início de batalha.
- Indicação de turno sobre o demônio e escolha manual também pelo painel.
- Relatório da última batalha consultável após o efeito visual.
- Controles globais de pausa e visibilidade e preferência para o Creeper.

## Roteiro de verificação gráfica

Em cada plataforma, abra uma cópia recém-extraída. Faça a batalha inicial, invoque pelo catálogo, monte dois times, escolha golpes e alvos, pause e retome uma luta, oculte e exiba os demônios e reabra o relatório. Teste a explosão com a preferência ligada e desligada. Repita com dois monitores e fatores de escala diferentes. Para medir CPU e GPU, registre médias de 60 segundos com oito demônios em repouso e outros 60 segundos em batalha, incluindo resolução, GPU e versão do sistema.

## Verificação destes pacotes

Os binários x64 foram compilados em Linux e por compilação cruzada para Windows. No Linux, passaram 554 verificações de núcleo e 484 amostras de animação. O ambiente de compilação bloqueou as conexões gráficas X11 e o socket local do aplicativo. A validação da interface em sessão gráfica, a execução em Windows, as medições de desempenho e os cenários de múltiplos monitores e escala continuam pendentes.

## Boneco de Neve

Invoque com `summon Snowman` ou selecione **Boneco de Neve** no catálogo.
Clique para ver uma reação aleatória, arraste para mover e use o submenu
**Boneco de Neve** para dançar, acenar ou sentar. Com o passeio ligado, ele
também alterna esses gestos com descanso e caminhada.

No Windows ou no Linux X11, deixe o cursor parado perto dele por dois segundos para que caia
neve junto à borda inferior da área útil do monitor. A animação não captura
cliques nem altera as janelas ou a barra de tarefas. Com as interações ligadas,
um Boneco de Neve participante concede **Manto de Neve** ao próprio time.
O manto converte afinidade Normal ou Fraca a Gelo em Resistência, preservando
imunidade, reflexão e absorção.

O painel oferece interações para Boneco de Neve, Pixie, High Pixie, Creeper e
Enderman. Fora de batalha, o Enderman se teleporta automaticamente e pode
levar um vizinho disponível. Pixie e High Pixie conservam a cura por proximidade.

### Charged Creeper

Um Creeper vivo que sobrevive a um golpe elétrico se transforma. Fora de
combate, Thor chama um raio sobre cada Creeper comum no mesmo monitor
enquanto as interações estão ativadas. O raio do Thor carrega sem tirar HP.
HP, SP e os cinco atributos dobram. A explosão por proximidade passa a causar
200 a 600 de dano e ganha mais partículas. A carga é salva com a instância.
O raio usa BTLEFF.BIN_9.png de docs/referencias/misc.zip.
