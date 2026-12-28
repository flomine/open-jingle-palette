<!-- Tradução de 14-cue-list.md: manter os arquivos atualizados no mesmo commit. -->

# 14. A lista de cues

[English](14-cue-list.md) | [Français](14-cue-list.fr.md) | [Español](14-cue-list.es.md) | Português (Brasil) · [Sumário](README.pt.md) · Anterior: [Sons vinculados](13-linked-sounds.pt.md) · Próximo: [Segurança no espetáculo](15-show-safety.pt.md)

> A aba **Cues**, o botão GO e as suas teclas podem ser ocultados: se estiverem faltando, marque *Lista de cues* de novo em **Configurações → Funções** (veja o [capítulo 8](08-settings.pt.md)). Os cues continuam no projeto.

No teatro, o som segue o roteiro. A aba **Cues** do painel lateral guarda a
**lista de cues** do espetáculo: linhas numeradas como *Q12 — o carteiro entra*, tocadas uma
depois da outra com um único grande botão **GO**. A lista de cues é salva com as paletas
e com o projeto, quando há um.

![A aba Cues](images/pt/tab-cues.png)

## Escrever a lista

**Adicionar** cria um cue depois do selecionado, com o número seguinte. Para cada cue:

- um **número** (texto livre: *12*, *Q12*, *3A*), um **título**, a referência ao **roteiro** (página
  ou linha) e uma **nota** para o operador;
- a sua **deixa**: as palavras, ou o que acontece no palco, que o cue espera. Ela aparece em
  letras grandes na tela cheia;
- o que ele **inicia**: ou **um grupo** (veja [Sons vinculados](13-linked-sounds.pt.md)) ou
  **uma lista de ações em botões**. Uma ação é *Tocar*, *Parar*, *Fade para um nível*,
  *Fade out e parar*, *Reiniciar* ou *Terminar a parte repetida*, com o seu próprio atraso, volume ou nível e tempo de fade. Qualquer
  botão pode ser usado, em qualquer paleta ou entre os jingles fixos; um cue continua encontrando o seu
  botão quando o botão é movido, mas não quando ele é limpo ou substituído por uma cópia.
  *Fade para um nível* com um tempo de fade 0 apenas define o volume;
- as **saídas** para onde vão os seus sons, só para este cue; senão, as do grupo ou as dos botões
  (veja [Várias saídas](03-playing.pt.md#várias-saídas));
- quando ele **começa**: *somente quando eu apertar GO*, *depois que o cue anterior começar* ou *depois que
  o cue anterior terminar*, com uma espera. Um cue que segue outro é marcado com **↪** na lista.

**Editar**, **Excluir**, **Subir** e **Descer** gerenciam a lista.

## Conduzir o espetáculo

O painel mostra o cue que tocou por último (*Agora*) e aquele que o GO vai disparar (*Próximo*), com a sua
referência ao roteiro e a sua nota.

- **GO**, ou a **barra de espaço** (a tecla pode ser mudada nas configurações; ela só é capturada
  enquanto o projeto tem cues), dispara o próximo cue e avança.
- **Desfazer GO** (ou **Backspace**, também configurável) desfaz o último GO: o que esse cue
  iniciou para com um fade curto, o que ele ainda tinha de iniciar é cancelado e o cursor
  volta para ele, pronto para disparar de novo. Ele não pode trazer de volta um som que o cue tinha
  parado, e só vale para o último GO: mover o cursor o torna definitivo.
- Um cue configurado para seguir outro começa sozinho, e o painel avisa. Apertar GO
  nesse meio-tempo o dispara na hora.
- **Voltar** e **Pular** movem o cursor sem tocar nada, e um **clique duplo**
  em um cue coloca o cursor nele: use-os nos ensaios ou quando os atores pulam uma página.
  Mover o cursor também cancela um cue que estava prestes a começar sozinho.
- **Fade geral** abaixa todos os sons durante a duração definida nas configurações (3 s por
  padrão), mesmo os sons marcados como *Continuar tocando*: para um blackout ou um intervalo.

*Parar tudo* (Escape) também cancela os cues que estavam prestes a começar.

### Em tela cheia

![A lista de cues em tela cheia](images/pt/cue-screen.png)

**Tela cheia** (ou **F11**) mostra o próximo cue em letras grandes, com a sua deixa, a sua
referência ao roteiro e a sua nota, o que está tocando e os cues que vêm depois. As teclas
funcionam como sempre; F11 de novo, ou *Fechar*, volta para a janela.

### Os ensaios

**Retomar aqui** recomeça do cue selecionado: tudo para, o cursor vai para esse cue, e os sons sem
fim que deveriam ser ouvidos nesse momento (a chuva iniciada três cues antes, no nível em que os
cues seguintes a deixaram) começam na hora. Os sons que têm um fim não são iniciados.

### Um som que dispara os cues

Um [marcador](04-adjusting-a-sound.pt.md#o-editor-de-forma-de-onda) em um som pode disparar um cue
quando o som chega nele: um blackout no último acorde, sempre no mesmo lugar. A lista de cues
continua então depois desse cue, mas nunca volta. Se você disparar o cue com o GO antes, o
marcador não o dispara de novo.

Um cue com a ação *Terminar a parte repetida* faz um som sair da parte que ele repete: a música
espera os atores, e o GO a leva para o final.

## De e para uma planilha

Muitos contrarregras preparam a lista em uma planilha. **Importar CSV…** lê um arquivo CSV
(do Excel, do LibreOffice ou do Google Planilhas; o separador é encontrado sozinho) com as
colunas *Número; Título; Roteiro; Nota; Inicia; Espera; Deixa*. *Inicia* fica vazio, `start` ou `end`
(depois que o cue anterior começa ou termina) e *Espera* é em segundos; a linha de cabeçalho é
opcional. Um cue cujo número já está na lista recebe o novo texto, mas mantém o que
faz; os outros são adicionados no fim. Os botões de um cue são escolhidos depois com
**Editar**. **Exportar CSV…** grava a mesma tabela, de modo que a lista pode ser corrigida na
planilha e importada de novo.

## No papel e por controle remoto

**PDF…** exporta a lista como uma tabela (número, cue, roteiro, o que faz, como começa,
nota) para o contrarregra.

Nas configurações de MIDI, *Lista de cues: GO*, *Lista de cues: desfazer GO*, *Lista de cues: voltar*, *Lista de cues: avançar* e *Fade geral*
podem ser vinculados a um pedal ou a um pad.
