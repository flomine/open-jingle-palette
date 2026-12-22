<!-- Tradução de 02-filling-a-palette.md: manter os arquivos atualizados no mesmo commit. -->

# 2. Preencher uma paleta

[English](02-filling-a-palette.md) | [Français](02-filling-a-palette.fr.md) | [Español](02-filling-a-palette.es.md) | Português (Brasil) · [Sumário](README.pt.md) · Anterior: [Primeiros passos](01-getting-started.pt.md) · Próximo: [Tocar](03-playing.pt.md)

## Atribuir sons

Há três maneiras de pôr um som em um botão:

- **Arrastar e soltar** um ou mais arquivos de áudio do seu gerenciador de arquivos sobre um botão.
  Vários arquivos preenchem os botões livres seguintes, em ordem.
- **Modo de atribuição**: clique em **Atribuir** (tecla **A**). Todos os botões ganham um contorno roxo;
  clique em um e escolha o seu arquivo.

  ![Modo de atribuição](images/pt/assign-mode.png)

- **Menu do botão**: clique com o botão direito em um botão e depois em **Atribuir um arquivo…**.

Quase qualquer formato de áudio funciona: MP3, WAV, FLAC, OGG, Opus, M4A/AAC, WMA, AIFF, MP2…
Um botão que está tocando não pode ser alterado: pare-o primeiro.

## O menu do botão

Clique com o botão direito em um botão (ou aperte a tecla **Menu** quando ele estiver em foco) para abrir o seu menu:

![O menu de um botão](images/pt/button-menu.png)

- **Tocar** / **Parar** e **Pausar** / **Retomar**
- **Atribuir um arquivo…**
- **Rótulo…**: texto exibido no botão no lugar do nome do arquivo
- **Cor**: dez cores predefinidas, **Outra…** para qualquer cor, ou **Sem cor**
- **Volume e efeitos…** e **Posição inicial…** (veja o [capítulo 4](04-adjusting-a-sound.pt.md))
- **Loop** e **Modo de reprodução** (veja o [capítulo 4](04-adjusting-a-sound.pt.md))
- **Tocar depois do sinal horário** (veja o [capítulo 6](06-time-announce-and-streams.pt.md))
- **Limpar**: esvazia o botão
- **Copiar**, **Colar** e **Colar só as configurações** (veja abaixo)
- **Linha** e **Coluna**: inserir ou excluir uma linha ou coluna (veja o [capítulo 5](05-palettes-and-hot-jingles.pt.md))
- Embaixo, em cinza: o caminho completo do arquivo

## Copiar e colar

**Copiar** (**Ctrl+C** com o ponteiro sobre o botão) memoriza um botão com todas as suas
configurações: som, rótulo, cor, volume, efeitos, posições inicial e final, loop e modo de
reprodução. **Colar** (**Ctrl+V**) o coloca em outro botão, na mesma paleta, em outra
paleta ou entre os jingles fixos. Se o destino já tiver um som, o programa pergunta
antes de substituí-lo.

**Colar só as configurações** (**Ctrl+Shift+V**) aplica apenas o volume, os efeitos e a
cor a um botão que já tem um som, que mantém o seu som, o seu rótulo e o seu modo de reprodução.
É um jeito rápido de dar o mesmo volume e os mesmos efeitos a vários botões.

Um botão que está tocando não pode ser alterado, então nada é colado nele.

## Mover e copiar arrastando

Um simples toque faz o botão tocar na hora; por isso, para arrastar um, mantenha **Shift** (para movê-lo) ou
**Ctrl** (para copiá-lo) pressionado enquanto aperta e arrasta, e solte-o sobre outro botão, na
paleta ou entre os jingles fixos.

- **Shift + arrastar** move o botão. Se o destino tiver um som, os dois botões trocam
  de lugar, de modo que nada se perde.
- **Ctrl + arrastar** copia o botão com todas as suas configurações. Se o destino tiver um som,
  o programa pergunta antes de substituí-lo.

Um botão que está tocando não pode ser movido nem substituído.

## Rótulos e cores

Por padrão, um botão mostra o nome do seu arquivo, com os sublinhados trocados por espaços
(`Door_slam.wav` vira *Door slam*). Use **Rótulo…** para escrever outra coisa, por
exemplo um número de cue ou um nome mais curto. Deixe vazio para voltar ao nome do arquivo.

As cores ajudam a achar um som num relance: por exemplo, uma cor por tipo de som
(ambientes, efeitos, música) ou por personagem. O texto fica automaticamente escuro sobre
cores claras.

A fonte, o tamanho dos rótulos e o que aparece nos cantos são escolhidos nas
configurações (veja o [capítulo 8](08-settings.pt.md)).
