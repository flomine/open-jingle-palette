<!-- Tradução de FEATURES.md: manter os arquivos atualizados no mesmo commit. -->

# Recursos

[English](FEATURES.md) | [Français](FEATURES.fr.md) | [Español](FEATURES.es.md) | Português (Brasil)

Uma lista completa do que o Open Jingle Palette sabe fazer. Para o que está planejado, veja o
[roteiro](ROADMAP.pt.md).

## Paletas e botões

- Paletas de 1 a 12 linhas de botões (5 linhas de 6 por padrão), quantas paletas você
  quiser, trocadas com um clique ou com Page Up / Page Down; adicionar, inserir e excluir linhas e
  colunas (de 3 a 10 colunas); uma linha ou coluna
  com sons só é excluída depois de movê-los para botões livres
- **Jingles fixos**: uma ou duas fileiras de botões que ficam disponíveis em qualquer paleta
- Rótulo e cor personalizados para cada botão; escolha da fonte e do tamanho do rótulo, dos
  números dos botões e das durações dos jingles exibidas nos botões
- Volume por botão exibido em dB ou em % (configuração global)
- Arrastar e soltar arquivos de áudio nos botões (vários arquivos preenchem os próximos botões livres)
- Copiar e colar um botão com todas as suas configurações (Ctrl+C / Ctrl+V), inclusive entre paletas
  e para os jingles fixos; **colar só as configurações** (Ctrl+Shift+V) aplica volume, efeitos e
  cor sem mudar o som
- Mover um botão arrastando-o com Shift pressionado (troca de lugar com o destino), copiá-lo com
  Ctrl pressionado
- Menu de clique com o botão direito em cada botão (ou a tecla Menu): tocar, pausar, atribuir um arquivo,
  rótulo, cor, volume e efeitos, posição inicial, loop, modo de reprodução, usar depois do
  sinal horário, limpar

## Reprodução

- Início instantâneo: o começo de cada botão fica pronto na memória, de modo que o som
  começa no instante em que o botão é apertado
- Toca quase qualquer formato de áudio por meio do FFmpeg: MP3, MP2, MP1, OGG/Vorbis, Opus,
  FLAC, WAV, AIFF, M4A/AAC, WMA, módulos de tracker e mais
- **Mixagem automática**: iniciar um jingle faz fade out dos que já estão tocando
- **Repetição automática**: apertar um botão que está tocando o reinicia em vez de pará-lo
- **Toque para tocar**: o jingle só toca enquanto o botão está pressionado
- **Modo de reprodução de cada botão**: seguir os botões principais, apertar de novo para parar, apertar
  de novo para reiniciar, ou tocar enquanto pressionado
- **Proteção contra parada**: um botão protegido continua tocando quando é apertado de novo ou quando
  a mixagem automática inicia outro jingle
- Loop, posição inicial (ponto de cue), posição final e deslocamento para cada botão; pausar e retomar
- Verificação pré-show: um botão confere se cada som existe e é decodificado, e informa o que está errado
- Um som que não pode tocar é sinalizado na barra de status e no registro; os outros continuam tocando
- Pré-carregamento: os sons do projeto são decodificados na memória, então nada é lido do disco durante a reprodução
- Reconexão da placa de som: a reprodução é retomada quando uma placa USB volta
- Recuperação após falha: o show reabre como estava, com um relatório e um registro de eventos
- Desfazer / refazer e backups automáticos datados das paletas
- Modo show: bloqueia toda ação de edição durante uma apresentação; desbloqueado por toque longo ou por um código
- Lista de cues: cues numerados com notas e referências ao roteiro, conduzidos com um grande botão GO (Espaço),
  encadeamento automático, desfazer GO, voltar / pular / ir para um cue nos ensaios, fade geral, exportação em PDF, importação / exportação em CSV (planilha), controle MIDI
- Sons vinculados: grupos de botões (também de outras paletas e dos jingles fixos) disparados com um único
  toque, cada um com seu próprio atraso, volume e ação (parar, fade para um nível, fade out, reiniciar)
- Ducking: uma voz abaixa os outros sons (todos, os da sua paleta ou os membros de um grupo) enquanto toca,
  com sua própria quantidade e seus próprios tempos de descida e de volta
- Lista de cues em tela cheia: o próximo cue com a sua deixa e as notas em letras grandes (F11)
- Retomada no ensaio: recomeçar de qualquer cue, com os ambientes que deveriam estar tocando
- Parte repetida dentro de um som, um número de vezes ou até que um cue a deixe terminar
- Marcadores em um som que disparam um cue
- Vários sons em um botão: uma playlist com crossfade opcional, ou um som sorteado a cada toque
- Editor de forma de onda: zoom, cursor de reprodução e marcadores arrastáveis de início, fim, deslocamento e fade
- Controle de volume em cada botão, travado por padrão (clique com o botão direito para destravar) para que
  não seja movido sem querer
- Normalização de volume (EBU R128) por botão ou para uma paleta inteira, medida em
  segundo plano
- Os sons continuam tocando quando outra paleta é exibida

## Efeitos

Definidos para cada botão e ouvidos ao vivo enquanto são ajustados:

- Volume
- Equalizador gráfico de 7 bandas (63 Hz a 16 kHz, ±12 dB)
- Distorção e bit crusher (rádio antigo, alto-falante danificado, voz de robô)
- Compressor e limitador, para nivelar o volume de um jingle falado ou de um ambiente
- Filtros passa-altas e passa-baixas (24 dB por oitava, frequência ajustável)
- Reverberação (quantidade, tamanho da sala, amortecimento) e eco (quantidade, tempo, repetições)
- Predefinições de efeitos: telefone, atrás de uma porta, megafone, catedral, sala pequena
- Reprodução reversa (arquivos de até 3 minutos)
- Loop contínuo: o fim de um som em loop se funde com o seu início
- Variação aleatória de tom e de volume a cada reprodução
- Pan (esquerda / direita) e largura estéreo, até o mono
- Fade in e fade out para cada botão (até 30 s), com curva linear, logarítmica ou em S
- Mudanças de tempo, de tom e de velocidade; as contagens regressivas mostram o tempo restante real

## Projetos

- **Tudo em um pen drive**: com uma pasta `openjp-data` ao lado do programa, as
  configurações, as paletas e os backups ficam no pen drive, compartilhados pela versão
  portátil do Windows e pelo AppImage do Linux
- Um **arquivo de projeto** (`.ojp`) guarda um show inteiro: paletas, jingles fixos, modos de reprodução e
  a pasta dos seus sons
- A **pasta de sons** de um projeto torna relativos os caminhos dos seus sons, de modo que o projeto
  possa ser levado a outro computador ou sistema operacional junto com os seus sons
- Lista de projetos recentes; o último projeto é reaberto ao iniciar
- **Reunir sons**: copia todos os sons do projeto para uma pasta `Sounds` ao lado do
  arquivo do projeto, para levar um show completo em uma única pasta
- Janela **Sons ausentes**: lista os sons que não foram encontrados e os revincula
  procurando em uma pasta (pelo nome e depois pelo tamanho e pela impressão digital do conteúdo) ou apontando um
  arquivo, o que também revincula os outros sons da mesma pasta que mudou de lugar
- As paletas atuais podem ser salvas como um primeiro projeto a qualquer momento

## Funções

- Cada parte do programa pode ser ocultada na aba Funções das configurações (lista de cues, sons vinculados, stream, hora certa, jingles fixos, saídas, janela de volume e efeitos, MIDI, modo show), com suas teclas e ações MIDI; nada é apagado e o que uma parte oculta contém é mantido; as opções de uma parte oculta ficam esmaecidas
- Na primeira inicialização, uma pergunta: mostrar tudo ou escolher as funções

## Exibição

- Grande contagem regressiva de sete segmentos do jingle no ar, com um aviso de fim de jingle configurável, uma barra de progresso, o tempo decorrido e o total, e o número de sons no ar
- O cue que o GO iniciaria em seguida, exibido na tela
- Barras de espectro animadas (24 bandas, do verde ao vermelho, com marcas de pico que descem), que podem ser desligadas
- Hora, data e número da semana, em formatos configuráveis
- Medidor de picos estéreo
- Tema escuro pensado para estúdios e palcos com pouca luz, e tema claro para salas iluminadas
- Indicadores nos cantos dos botões como letras ou como ícones, legíveis em qualquer cor de botão
- Botões em relevo, de aspecto 3D (degradê, borda clara, sombra), que podem ser trocados por botões planos
- Um arquivo de registro para relatórios de erro (versão, sistema, dispositivos, problemas), com um modo detalhado opcional e um botão para copiar as informações de diagnóstico
- Painel lateral à direita ou à esquerda da janela, como você preferir

## Hora certa e streams

- **Hora certa**: toca um sinal horário (seis bipes integrados ou qualquer som) em um minuto e
  segundo escolhidos, seguido opcionalmente de um jingle, uma vez ou a cada hora; pode fazer
  fade out do stream de rede antes
- Reprodução de rádios da internet e streams de rede (HTTP, HTTPS, Icecast, Shoutcast…)

## Saídas de áudio

- Escolha do dispositivo de saída de áudio; continua funcionando sem placa de som
- **Saída auxiliar**: uma cópia dos jingles em um segundo dispositivo, com seu próprio nível e
  sem ser afetada pelo volume principal, por exemplo para alimentar um encoder de streaming por meio de um
  cabo de áudio virtual
- **Várias saídas**: até sete saídas além da principal, cada uma em um par de canais de qualquer
  placa de som; um botão, um grupo ou um cue escolhe em quais toca
- **Pré-escuta** nos fones: um botão, ou as janelas de forma de onda e de efeitos, sem enviar nada
  ao ar
- Medidor de nível, volume, limitador e atraso (para alinhar as saídas) para cada saída
- Se uma placa de som desaparece, os seus sons vão para a saída principal ou para uma placa de
  reserva, e voltam com ela

## Controle

- **Música ⏯**: pausa e retoma o player de música do computador (Linux e Windows)
- Atalhos de teclado (abaixo)
- **Controle MIDI**: toque os botões e os jingles fixos, pare tudo, troque de paleta ou alterne
  os modos a partir de um teclado MIDI, controlador de pads ou mesa de som, configurado por aprendizado;
  pads mantidos pressionados funcionam com o toque para tocar, e as trocas de programa podem selecionar a paleta

### Atalhos de teclado

| Tecla                | Ação                                                 |
|----------------------|------------------------------------------------------|
| Espaço / Enter       | Apertar o botão em foco (Tab alterna entre os botões) |
| Espaço (configurável) | GO, quando há uma lista de cues                       |
| Backspace (configurável) | Desfazer o último GO                                |
| Esc                  | Parar todos os jingles                               |
| M                    | Mixagem automática ligada/desligada                  |
| R                    | Repetição automática ligada/desligada                |
| H                    | Toque para tocar ligado/desligado                    |
| A                    | Modo de atribuição: clique em um botão para escolher o seu arquivo |
| P                    | Pré-escuta ligada/desligada: os botões tocam nos fones |
| E                    | Nova paleta                                          |
| N                    | Hora certa ligada/desligada                          |
| C                    | Escolher o jingle tocado depois do sinal horário     |
| L                    | Ir para o endereço do stream                         |
| Page Up / Page Down  | Paleta anterior / próxima                            |
| F11                  | Lista de cues em tela cheia, liga / desliga          |

## Arquivos e configurações

- Importação de arquivos `palette.ini` do Jingle Palette, com conversão automática dos
  caminhos do Windows e busca dos arquivos que mudaram de lugar
- Exportação e importação de todas as paletas como backup JSON
- Paletas salvas automaticamente e de forma atômica após cada alteração
- Verificação de uma nova versão pela caixa Sobre, ou ao iniciar se estiver ativada
- Interface em inglês, francês, italiano, espanhol, alemão, grego, húngaro e português do Brasil
- Roda em Linux e Windows; uma versão **beta** para macOS (Apple silicon) também é compilada e
  procuramos testadores
