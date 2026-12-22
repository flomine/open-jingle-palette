<!-- Tradução de 07-midi.md: manter os arquivos atualizados no mesmo commit. -->

# 7. Controle MIDI

[English](07-midi.md) | [Français](07-midi.fr.md) | [Español](07-midi.es.md) | Português (Brasil) · [Sumário](README.pt.md) · Anterior: [Hora certa e streams](06-time-announce-and-streams.pt.md) · Próximo: [Configurações](08-settings.pt.md)

> O botão **MIDI** pode ser ocultado: se estiver faltando, marque MIDI de novo em **Configurações → Funções** (veja o [capítulo 8](08-settings.pt.md)). Enquanto o MIDI está oculto, a porta fica fechada e nenhuma mensagem MIDI faz nada.

Um teclado MIDI, um controlador de pads ou uma mesa de som com MIDI pode tocar os botões:
prático em uma cabine pequena, ou para manter os olhos no palco.

![A janela MIDI](images/pt/midi.png)

## Configurar um controlador

1. Conecte o controlador e depois clique em **MIDI** na parte de baixo da janela.
2. Escolha-o em **Entrada MIDI**. A janela confirma que está ouvindo; apertar um pad
   mostra o que foi recebido.
3. Na tabela, selecione uma ação, clique em **Aprender** (ou clique duas vezes na ação) e depois
   aperte a tecla, o pad ou o botão a usar. A próxima ação é selecionada automaticamente, de modo que uma
   fileira inteira de pads é aprendida em poucos segundos.
4. **Limpar** remove o vínculo selecionado, **Limpar tudo** remove todos.
5. Clique em **OK** para guardar os vínculos.

## O que pode ser controlado

- **Botão 1** a **Botão 30**: os botões da paleta exibida
- **Jingle fixo H1** a **H12**
- **Parar tudo**, **Próxima paleta**, **Paleta anterior**
- **Mixagem automática**, **Repetição automática**, **Toque para tocar**, **Modo de atribuição** e **Hora certa**
  ligado/desligado

Soltar um pad age como soltar o botão do mouse: com o toque para tocar (ou um botão no modo
*Tocar enquanto pressionado*), o som dura enquanto o pad estiver pressionado.

Notas e controladores funcionam. Um controlador conta como pressionado a partir do valor 64.

**As mensagens de troca de programa selecionam a paleta**: quando marcada, o programa 1 mostra a
primeira paleta da lista, o programa 2 a segunda, e assim por diante.

## Bom saber

- Conecte o controlador antes de abrir a janela MIDI, ou escolha-o de novo na lista.
- Os vínculos são guardados e a mesma entrada é aberta na próxima inicialização.
- Enquanto a janela MIDI está aberta, o controlador não toca nada.
