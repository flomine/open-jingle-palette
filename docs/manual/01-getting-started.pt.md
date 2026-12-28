<!-- Tradução de 01-getting-started.md: manter os arquivos atualizados no mesmo commit. -->

# 1. Primeiros passos

[English](01-getting-started.md) | [Français](01-getting-started.fr.md) | [Español](01-getting-started.es.md) | Português (Brasil) · [Sumário](README.pt.md) · Próximo: [Preencher uma paleta](02-filling-a-palette.pt.md)

## Instalar e iniciar

Baixe a versão mais recente na
[página de versões](https://github.com/flomine/open-jingle-palette/releases):

- **Windows**: execute o instalador (`…-setup.exe`) e depois inicie o *Open Jingle Palette* pelo
  menu Iniciar. O zip portátil também serve: descompacte-o e execute `openjp.exe`.
- **macOS** (beta): abra o `.dmg` e arraste o aplicativo para *Aplicativos*; na primeira vez,
  clique nele com o botão direito e escolha *Abrir* (veja a [página de download](../DOWNLOAD.pt.md)). Procuramos testadores.
- **Linux**: torne o AppImage executável (`chmod +x OpenJinglePalette-*.AppImage`) e
  execute-o.

Na primeira inicialização, o programa pergunta se deve mostrar tudo ou deixar você escolher as partes com que
trabalha (veja **Funções** no [capítulo 8](08-settings.pt.md)); depois a janela mostra uma
paleta vazia chamada *Minha paleta*.

## A janela

![A janela principal](images/pt/overview.png)

1. **Tela**: a contagem regressiva do som no ar em grandes dígitos de sete segmentos, o seu nome
   e a paleta, uma barra de progresso, as barras de espectro, a hora, a data e o número da semana
   (veja o [capítulo 3](03-playing.pt.md)). A contagem regressiva fica vermelha alguns segundos antes do fim.
2. **Medidor de picos**: o nível dos canais esquerdo e direito.
3. **Jingles fixos**: botões que ficam na tela em qualquer paleta
   (veja o [capítulo 5](05-palettes-and-hot-jingles.pt.md)).
4. **Botões da paleta**: um som cada, 5 linhas de 6 por padrão (a grade pode ser alterada, veja o
   [capítulo 5](05-palettes-and-hot-jingles.pt.md)). O número fica no canto superior esquerdo,
   e a duração ou o tempo restante no canto inferior direito.
5. **Painel lateral**: a lista de paletas, a hora certa e o stream de rede.
6. **Modos**: *Mixagem automática*, *Repetição automática*, *Toque para tocar*, *Atribuir* e *Pré-escuta*
   (veja o [capítulo 3](03-playing.pt.md)).
7. **Volume**: o volume geral da saída principal.
8. **Parar tudo**: para todos os sons de uma vez (tecla **Esc**). Ao lado: *MIDI*,
   *Configurações* e *Sobre*.

## Ler um botão

![Botões em diferentes estados](images/pt/buttons.png)

- **Cinza**: um som está atribuído e pronto.
- **Verde**: tocando. A parte já tocada é mais escura, e o tempo restante aparece
  no canto. Um botão verde-claro está fazendo fade out.
- **Colorido**: uma cor escolhida para o botão. Enquanto ele toca, uma faixa da sua cor
  continua visível à esquerda.
- **Vermelho com «arquivo não encontrado»**: o arquivo de som mudou de lugar ou foi apagado.
- **Escuro**: botão vazio, um pouco mais escuro que os outros.
- **Contorno vermelho**: o som termina em poucos segundos.

Estas descrições usam o esquema de cores escuro. No esquema claro, os cinzas ficam
claros e os botões vazios são os mais pálidos (veja [Configurações](08-settings.pt.md)).

Pequenos selos no canto superior direito mostram as configurações do botão:

| Selo | Significado |
|------|-------------|
| ⟳ | Loop |
| dB | Volume individual |
| FX | Efeitos (equalizador, reverberação, velocidade) |
| CUE | Posição inicial |
| PARAR / REP / SEGURAR | Modo de reprodução próprio: apertar de novo para parar, para reiniciar, ou tocar enquanto pressionado |
| MANTER | Protegido: não é parado por um segundo toque nem pela mixagem automática |
| DUCK | Ducking: abaixa os outros sons enquanto toca (veja o [capítulo 13](13-linked-sounds.pt.md)) |
| LU | Volume normalizado (veja o [capítulo 4](04-adjusting-a-sound.pt.md)) |

Se você prefere imagens a letras, marque **Mostrar os indicadores dos botões como ícones** nas
[configurações](08-settings.pt.md). Cada selo vira então um pequeno ícone sobre um disco escuro, que
continua legível em qualquer cor de botão: uma seta circular (loop), um alto-falante (volume
individual), uma faísca (efeitos), uma bandeira (posição inicial), um quadrado (PARAR), uma barra com uma seta
apontando de volta para ela (REP), uma seta sobre uma barra (SEGURAR), um cadeado (MANTER), três
barras iguais (normalizado) e uma seta apontando para baixo sobre uma linha (DUCK).

## Salvar

Não há nada a salvar: cada alteração é gravada no disco imediatamente. Para guardar uma cópia
de todas as suas paletas, use **Exportar…** na aba *Paletas*
(veja o [capítulo 5](05-palettes-and-hot-jingles.pt.md)).

Quando você fecha a janela com um som tocando, o programa pede confirmação.
