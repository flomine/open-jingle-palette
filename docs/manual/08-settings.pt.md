<!-- Tradução de 08-settings.md: manter os arquivos atualizados no mesmo commit. -->

# 8. Configurações

[English](08-settings.md) | [Français](08-settings.fr.md) | [Español](08-settings.es.md) | Português (Brasil) · [Sumário](README.pt.md) · Anterior: [Controle MIDI](07-midi.pt.md) · Próximo: [Vindo do Jingle Palette](09-coming-from-jingle-palette.pt.md)

Clique em **Configurações** no canto inferior direito. A janela tem sete abas: **Funções**, **Áudio**, **Saídas**,
**Lista de cues**, **Modo show**, **Exibição** e **Botões de jingle**.

![A janela de configurações](images/pt/settings.png)

## Funções

A primeira aba da janela de configurações, **Funções**, lista as partes do programa
que podem ser ocultadas: a lista de cues, os sons vinculados, o stream, a hora certa, os
jingles fixos, as saídas e a pré-escuta, a janela de volume e efeitos de um botão, o MIDI e o modo show. Desmarque o que você não usa.

- Uma parte oculta some da janela, e suas teclas e ações MIDI deixam de funcionar, de modo
  que uma tecla nunca inicie algo que você não vê.
- Nada é apagado. Um projeto que contém cues, grupos ou jingles fixos os mantém, e a
  janela avisa isso sob a parte desmarcada. Marque-a de novo e tudo volta.
- **Mostrar tudo** marca todas as caixas.
- As opções de uma parte desligada (as teclas da lista de cues, as fileiras de jingles fixos) ficam
  esmaecidas nas suas abas.

Na primeiríssima inicialização, o programa pergunta se deve mostrar tudo ou deixar você escolher.

## Áudio

- **Dispositivo de saída**: a placa de som ou a saída usada. *Padrão do sistema* segue as
  configurações do sistema. Se o dispositivo escolhido estiver ausente, o programa usa o padrão e avisa;
  sem nenhum dispositivo, ele continua funcionando em silêncio.
- **Saída auxiliar**: um segundo dispositivo que recebe uma cópia dos sons, por exemplo
  um cabo de áudio virtual que alimenta um encoder de streaming, ou um gravador. O controle de
  **Volume** principal não a afeta, de modo que abaixar os alto-falantes do estúdio nunca muda o que é
  enviado. **Nível auxiliar** define o seu próprio nível.
- **Fade da mixagem automática**: quanto tempo a mixagem automática leva para fazer fade out dos outros sons.
- **Meta de normalização**: o volume, em LUFS, ao qual os botões normalizados são levados
  (−23 por padrão).

## Saídas

![A aba Saídas](images/pt/settings-outputs.png)

Uma saída é um par de canais de uma placa de som. Além da saída principal, escolhida na aba
*Áudio*, é possível configurar até sete outras: um alto-falante nos bastidores para um telefone
que toca em cena, os retornos, o saguão… A última linha é a dos **fones**, usados na
[pré-escuta](03-playing.pt.md#os-modos).

- **Nome**: o nome mostrado nos menus. É livre: *Bastidores*, *Saguão*.
- **Placa de som** e **Canais**: onde a saída está ligada. Uma placa com quatro ou oito saídas
  pode servir a várias linhas, cada uma no seu par de canais.
- **Limitador**: nenhum som sai acima deste nível. Vem ajustado em −0,1 dB, o suficiente para
  evitar a distorção de vários sons fortes ao mesmo tempo. 0 dB o desativa.
- **Atraso**: segura a saída em até 500 ms, para que duas saídas sejam ouvidas juntas. Uma saída em uma segunda placa de som chega com cerca de 0,05 a 0,1 s de atraso: dê um atraso à saída principal e aumente até o eco sumir. Deixe 0 quando as saídas não forem ouvidas ao mesmo tempo.
- **Reserva: principal**: quando a placa de som desta saída não está conectada, os seus sons vão
  para a saída principal em vez de se perderem.
- **Reserva da saída principal**: a placa de som que assume se a da saída principal for
  desconectada durante um show, até ela voltar.

Estas configurações pertencem ao computador, não ao projeto. Um projeto guarda apenas os números
das saídas que os seus botões usam: em outro computador, configure os mesmos números com as
placas de som que houver lá.

## Lista de cues

- **Tecla GO**: a tecla que dispara o próximo cue (Espaço por padrão).
- **Tecla Desfazer GO**: a tecla que desfaz o último GO (Backspace por padrão).
- **Duração do fade geral**: quanto tempo o **Fade geral** leva para abaixar tudo.

Estas opções ficam esmaecidas quando a lista de cues está desligada em **Funções**.

## Exibição

- **Aviso de fim**: quantos segundos antes do fim a tela e o botão ficam vermelhos;
  0 desliga o aviso. **Cor do aviso** escolhe a sua cor.
- **Formato da hora** e **Formato da data**: por exemplo `HH:mm:ss` e `dddd d MMMM yyyy`; a
  **Pré-visualização** mostra o resultado.
- **Mostrar o espectro do som na tela**: as barras entre o texto e a contagem regressiva
  (ligado por padrão). Elas são omitidas quando a janela é estreita demais.
- **Manter a janela acima das outras**: útil quando outro programa roda na mesma
  tela.
- **Idioma**: inglês, francês, italiano, espanhol, alemão, grego, húngaro, português do Brasil ou o idioma do sistema. A mudança vale na próxima
  inicialização.
- **Esquema de cores**: escuro (o padrão, confortável para os olhos em um estúdio com pouca luz) ou claro
  (para uma sala iluminada). Muda na hora, sem reiniciar. O relógio e o medidor
  de nível ficam sobre uma tela escura nos dois.
- **Registro detalhado (cada toque em um botão)**: o arquivo de registro sempre guarda problemas e
  eventos úteis; isto também grava cada botão apertado, para achar um problema ocorrido
  durante um show (veja [Solução de problemas](11-troubleshooting.pt.md)).
- **Painel lateral**: à direita (o padrão) ou à esquerda. O painel de abas (paletas, hora, stream,
  projeto, grupos) troca de lado na hora, por exemplo para atender um operador canhoto ou
  a disposição da mesa.
![Configurações, esquema claro](images/pt/settings-light.png)
- **Verificar uma nova versão ao iniciar**: pergunta ao GitHub qual é a versão mais recente e mostra um
  link quando há uma mais nova. Nada mais é enviado. A mesma verificação está disponível a qualquer
  momento em **Sobre**.
- **Configurações salvas em**: aparece somente quando o programa usa uma pasta
  `openjp-data`, por exemplo em um pen drive; indica qual (veja [Tudo em um pen
  drive](12-projects.pt.md#tudo-em-um-pen-drive)).

## Botões de jingle

- **Fonte do rótulo**, **Negrito** e **Maior tamanho do rótulo**: os rótulos diminuem para caber em botões
  pequenos, mas nunca passam deste tamanho.
- **Mostrar os números dos botões** e **Mostrar a duração dos jingles parados**: os pequenos textos nos
  cantos.
- **Mostrar o volume de cada botão em % em vez de dB**: o controle de volume e o selo
  usam a porcentagem do nível original (100 % é 0 dB). Os arquivos não são afetados.
- **Mostrar um controle de volume em cada botão**: o controle travável ao longo da borda direita.
- **Mostrar os indicadores dos botões como ícones**: loop, modo de reprodução, posição inicial,
  volume, normalização, efeitos e continuar tocando aparecem como pequenos ícones em discos escuros
  em vez de letras (veja [Primeiros passos](01-getting-started.pt.md)).
- **Botões em relevo (aspecto 3D)**: um degradê, uma borda clara e uma sombra dão um pouco de
  relevo aos botões; um botão pressionado ou tocando afunda. Desmarque para botões planos.
- **Jingles fixos**: nenhum, uma fileira (6 botões) ou duas fileiras (12 botões).
