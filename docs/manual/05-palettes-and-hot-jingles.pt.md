<!-- Tradução de 05-palettes-and-hot-jingles.md: manter os arquivos atualizados no mesmo commit. -->

# 5. Paletas e jingles fixos

[English](05-palettes-and-hot-jingles.md) | [Français](05-palettes-and-hot-jingles.fr.md) | [Español](05-palettes-and-hot-jingles.es.md) | Português (Brasil) · [Sumário](README.pt.md) · Anterior: [Ajustar um som](04-adjusting-a-sound.pt.md) · Próximo: [Hora certa e streams](06-time-announce-and-streams.pt.md)

## Paletas

Uma paleta é uma página de botões, 5 linhas de 6 por padrão. Use quantas precisar: uma por programa, por
show, por ato ou por cena.

![A aba Paletas](images/pt/tab-palettes.png)

A aba **Paletas** do painel lateral as lista:

- Clique em um nome, ou use **▲** / **▼** (teclas **Page Up** / **Page Down**), para exibir uma
  paleta. Os sons que estão tocando continuam tocando quando você troca de paleta.
- **Nova** (tecla **E**) cria uma paleta vazia.
- **Renomear** (ou clique duas vezes no nome).
- **Duplicar** faz uma cópia, por exemplo para preparar uma variante de um show.
- **Normalizar a paleta** leva todos os seus sons ao mesmo volume (veja *Ajustar um
  som*).
- **Excluir** pede confirmação e se recusa enquanto um som da paleta estiver tocando.

## Linhas e colunas

Cada paleta tem de 1 a 12 linhas e de 3 a 10 colunas, por exemplo 4 colunas em uma
tela sensível ao toque pequena. A caixa **Grade** na parte de baixo da aba **Paletas** mostra o
tamanho. **+ linha** e **+ coluna** adicionam uma embaixo ou à direita; **− linha** e
**− coluna** excluem a última.

Para trabalhar no meio da paleta, clique com o botão direito em um botão e use o submenu **Linha** ou
**Coluna** dele: inserir antes ou depois, ou excluir. As linhas ou
colunas seguintes se movem com ela, e os botões mantêm as suas configurações.

![Os submenus Linha e Coluna de um botão](images/pt/row-menu.png)

Uma linha ou coluna que contém sons nunca é excluída junto com os sons. O programa cita
os botões no caminho (por exemplo «A linha 4 contém 2 sons (botões 19, 22)») e propõe
movê-los para botões livres, os mais próximos depois da linha ou da coluna, antes de excluí-la.
Se não houver botões livres suficientes, nada muda. A grade não muda enquanto
um som da paleta estiver tocando.

Os botões são numerados linha por linha, de modo que inserir ou excluir uma linha ou coluna muda o
número dos botões seguintes, o que importa para os vínculos MIDI.

## Jingles fixos

A fileira acima da paleta guarda os **jingles fixos** (H1, H2…). Eles ficam na tela
em qualquer paleta exibida: vinheta da emissora, aplausos, um som de blackout, uma música para cobrir um
problema técnico…

Funcionam como os outros botões: arraste um arquivo para eles, clique com o botão direito para ver o menu.
As configurações escolhem uma fileira (6 botões), duas fileiras (12 botões) ou nenhuma
(veja o [capítulo 8](08-settings.pt.md)).

## Projetos

Para guardar um show inteiro em um arquivo e levá-lo a outro computador com os seus sons, veja o
[capítulo 12](12-projects.pt.md).

## Backups e transferências

- **Exportar…** salva todas as paletas e os jingles fixos em um arquivo JSON: um backup, ou um jeito
  de levá-los a outro computador.
- **Importar…** adiciona as paletas desse arquivo às atuais. Também lê os arquivos
  `palette.ini` do Jingle Palette (veja o [capítulo 9](09-coming-from-jingle-palette.pt.md)).

O arquivo exportado contém os caminhos dos sons, não os sons em si. Em
outro computador, mantenha as mesmas pastas, ou reatribua os botões exibidos como
*arquivo não encontrado*.
