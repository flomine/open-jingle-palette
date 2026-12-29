<!-- Tradução de 03-playing.md: manter os arquivos atualizados no mesmo commit. -->

# 3. Tocar

[English](03-playing.md) | [Français](03-playing.fr.md) | [Español](03-playing.es.md) | Português (Brasil) · [Sumário](README.pt.md) · Anterior: [Preencher uma paleta](02-filling-a-palette.pt.md) · Próximo: [Ajustar um som](04-adjusting-a-sound.pt.md)

## Tocar e parar

- **Clique** em um botão para tocar o seu som. Ele começa imediatamente: o começo de cada
  som é mantido pronto na memória.
- **Clique de novo** para pará-lo (a menos que os modos abaixo digam outra coisa).
- Vários botões podem tocar ao mesmo tempo.
- **Parar tudo** (tecla **Esc**) para todos os sons de uma vez. Ele não para o stream
  de rede.

Pelo teclado, mova-se entre os botões com **Tab** e aperte **Espaço** ou **Enter**.

## Pausar

Clique com o botão direito em um botão que está tocando e escolha **Pausar**. O botão pisca; clique nele (ou
escolha **Retomar**) para continuar de onde parou.

## A tela

![A tela](images/pt/display.png)

A grande contagem regressiva mostra o tempo restante do último som iniciado. Quando esse som
termina, ela mostra o anterior que ainda está tocando. Um loop mostra *LOOP* no lugar de um tempo.

Sob a contagem regressiva, uma barra fina mostra quanto do som já tocou, com o tempo decorrido e o
total (*0:03 / 0:07*) e, quando vários sons estão no ar, quantos são. Se o projeto tem
uma lista de cues, a esquerda da tela mostra o cue que o próximo **GO** vai iniciar. Entre o texto e a contagem regressiva,
barras mostram o espectro do som, dos graves à esquerda aos agudos à direita, em verde,
amarelo e vermelho, com uma marca que desce lentamente atrás de cada pico (pode ser desligado nas
configurações). A contagem regressiva
e o relógio são desenhados como um mostrador de sete segmentos; um formato de hora com letras (como
AM/PM) usa a fonte normal.

Alguns segundos antes do fim (3 por padrão, veja o [capítulo 8](08-settings.pt.md)), a
tela pisca em vermelho e o botão ganha um contorno vermelho: é hora de deixar o próximo som pronto.

## Os modos

Os cinco botões no canto inferior esquerdo mudam a maneira como os botões reagem. O atalho de teclado
de cada um aparece na sua dica.

- **Mixagem automática** (tecla **M**): iniciar um som faz fade out dos que já estão tocando. O
  fade dura 1,5 segundo por padrão (veja o [capítulo 8](08-settings.pt.md)). Útil no ar
  para encadear jingles; muitas vezes fica desligada no teatro, onde um ambiente e um efeito tocam
  juntos.
- **Repetição automática** (tecla **R**): clicar em um botão que está tocando o reinicia do começo
  em vez de pará-lo.
- **Toque para tocar** (tecla **H**): o som toca só enquanto o botão está pressionado, como
  uma campainha. A repetição automática e o toque para tocar se excluem mutuamente.
- **Atribuir** (tecla **A**): o próximo clique escolhe o arquivo de um botão
  (veja o [capítulo 2](02-filling-a-palette.pt.md)).
- **Pré-escuta** (tecla **P**): os botões tocam só nos fones, e nada é enviado ao ar. Os sons
  que já estão no ar continuam. Clique de novo no botão para pará-lo e aperte **P** outra vez
  para voltar ao normal. **Pré-escuta** no menu de um botão faz o mesmo com um único som. Os
  fones são escolhidos na aba **Saídas** das configurações, na última linha.

Cada botão também pode ter o seu próprio modo, independentemente do que estes botões indicam
(veja o [capítulo 4](04-adjusting-a-sound.pt.md)).

## Volume

O controle **Volume** define o nível da saída principal. Ele não altera o
volume individual dos botões, nem a saída auxiliar
(veja o [capítulo 8](08-settings.pt.md)).

## A música de outro programa

**Música ⏯** pausa o player de música do computador (Spotify, VLC, um navegador…) e o
retoma, como a tecla de mídia de um teclado: pare a música de espera, toque os seus jingles
e volte a ligá-la. O botão não escolhe a faixa nem altera o volume. No Linux são pausados os
players que estiverem tocando; no Windows a tecla de mídia é enviada ao player que o Windows
escolher. O botão não existe no macOS e pode ser ocultado na aba **Funções** das
configurações. Um pad MIDI pode ser ligado a ele.

No Ubuntu, um Firefox instalado como snap recusa um programa iniciado pelo gerenciador de arquivos. O botão então passa o pedido pelo gerenciador de sessão do sistema (`systemd-run`), somente para saber se o player está tocando e para pausá-lo ou retomá-lo.

## Várias saídas

![A aba Saídas do painel lateral](images/pt/tab-outputs.png)

Um som pode ir para um alto-falante diferente dos outros: um telefone que toca em cena, a chuva
nos retornos. Configure as saídas nas configurações ([capítulo 8](08-settings.pt.md)), depois
escolha **Saída** no menu de um botão e marque uma ou várias. Uma pequena seta com o número da
saída aparece no botão. Um botão deixado em *Saída principal* toca como antes.

Um [grupo](13-linked-sounds.pt.md) e um [cue](14-cue-list.pt.md) também podem escolher as saídas;
a escolha do cue vem antes da do grupo, que vem antes da do botão.

A aba **Saídas** do painel lateral mostra um medidor de nível e um volume para cada saída,
inclusive os fones.
