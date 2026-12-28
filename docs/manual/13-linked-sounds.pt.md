<!-- Tradução de 13-linked-sounds.md: manter os arquivos atualizados no mesmo commit. -->

# 13. Sons vinculados

[English](13-linked-sounds.md) | [Français](13-linked-sounds.fr.md) | [Español](13-linked-sounds.es.md) | Português (Brasil) · [Sumário](README.pt.md) · Anterior: [Projetos](12-projects.pt.md) · Próximo: [A lista de cues](14-cue-list.pt.md)

> A aba **Grupos** e o menu *Grupo* dos botões podem ser ocultados: se estiverem faltando, marque *Sons vinculados* de novo em **Configurações → Funções** (veja o [capítulo 8](08-settings.pt.md)). Os grupos que já estão no projeto continuam funcionando.

Alguns efeitos são feitos de vários sons: um trovão, a chuva dois segundos depois, uma porta batendo
aos cinco. Um **grupo** vincula os botões dessa cena para que um único toque inicie todos eles,
cada um no momento certo.

## Criar um grupo

1. Clique com o botão direito em um botão e escolha **Grupo › Novo grupo…**; dê um nome ao grupo.
2. Clique com o botão direito nos outros botões da cena e escolha **Grupo** e depois o nome do
   grupo. Botões de outras paletas e jingles fixos podem entrar no mesmo grupo.

Cada botão de um grupo mostra o nome do grupo no canto inferior esquerdo. A aba **Grupos**
do painel lateral lista os grupos com o seu número de botões, e tem *Iniciar*, *Parar*,
*Novo*, *Renomear* e *Excluir* (excluir um grupo mantém os seus botões e os seus sons).

**Saídas…** na mesma aba envia todos os sons do grupo para as
[saídas](03-playing.pt.md#várias-saídas) escolhidas quando o grupo é iniciado, digam o que
disserem os botões.

## O que cada botão faz

**Grupo › Papel no grupo…** define o que um botão faz quando o grupo inicia:

- **Tocar**: o som começa depois do seu **atraso** (0 significa na hora). O seu volume pode ser aumentado
  ou diminuído para este grupo (*volume somado ao seu próprio*) sem mexer no botão.
- **Parar**: o som é parado, por exemplo um ambiente calmo.
- **Fade para um nível**: o som desce (ou sobe) até um nível, relativo ao seu próprio volume,
  durante um **tempo de fade**: um ambiente descendo até −12 dB sob o trovão.
- **Fade out e parar**: o som faz fade out e depois para.
- **Reiniciar**: o som recomeça do seu início.
- **Terminar a parte repetida**: um som que [repete uma parte](04-adjusting-a-sound.pt.md#o-editor-de-forma-de-onda)
  a toca até o fim e depois continua.

Cada botão mantém os seus próprios efeitos, posição inicial e fades. Os sons que foram iniciados por
um grupo, mas cujo botão está em *Continuar tocando*, não são parados pelo grupo.

## Iniciar e parar

Apertar qualquer botão cujo papel seja **Tocar** inicia o grupo inteiro. Apertar um de novo enquanto
o grupo está rodando o para: os sons que tocam param, e os que ainda esperam pelo seu
atraso são cancelados. O botão *Parar tudo* também para os grupos. Um botão que faz algo
diferente de tocar (parar, fade, reiniciar) não é um gatilho: apertá-lo se comporta como qualquer outro
botão. No modo *Tocar enquanto pressionado*, um botão funciona sozinho.

Com a *Mixagem automática* ligada, iniciar um grupo faz fade out dos sons que não fazem parte dele.

Copiar um botão, duplicar uma paleta ou importar paletas não copia a participação em
grupos: uma cópia é um botão novo, não outro membro.

## Ducking: uma voz sobre uma trilha musical

O ducking abaixa os outros sons enquanto um som toca e depois os deixa voltar. Ele não
precisa de um grupo: clique com o botão direito no botão da **voz** e escolha **Ducking…**.

- **Abaixar em**: quanto os outros sons descem, em dB (−12 dB por padrão).
- **Descida** e **Volta**: quanto tempo os outros sons levam para descer quando a
  voz começa e para voltar quando ela termina.
- **Abaixa**: todos os outros sons (o stream incluído), só os da mesma
  paleta, ou só os membros de um grupo que você escolhe. O grupo é o jeito de dizer exatamente
  quais sons são trilhas musicais. Excluir o grupo remove essa escolha.

Pause a voz ou faça fade out dela e os outros voltam. Um som que é iniciado enquanto a
voz toca começa já abaixado. Os sons que fazem ducking nunca são abaixados, então
duas vozes não se abaixam entre si. O ducking é guardado com o botão, na sua paleta ou
projeto, e um pequeno selo mostra quais botões fazem ducking.
