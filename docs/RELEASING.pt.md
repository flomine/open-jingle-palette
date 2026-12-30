# Publicar uma versão

[English](RELEASING.md) | [Français](RELEASING.fr.md) | [Español](RELEASING.es.md) | Português (Brasil)

Uma versão só é publicada quando as verificações automáticas e manuais abaixo passam.

## 1. Verificações automáticas

No Linux, com o necessário para [compilar](BUILDING.pt.md):

```sh
tools/release_tests.sh vX.Y.Z
```

O comando compila do zero, recusa avisos do compilador, executa todos os testes, verifica as
versões, as traduções, a documentação e o site, e depois faz o programa tocar em placas de
som virtuais. O som do computador não é alterado.

## 2. O que os cenários de usuário cobrem

Eles controlam a janela inteira com o mouse e o teclado, e escutam o que chega à placa de som
([tests/tst_scenarios.cpp](../tests/tst_scenarios.cpp)):

- montar um espetáculo arrastando arquivos, e reencontrá-lo depois de reiniciar;
- vários sons juntos, auto mix, som enquanto o botão está pressionado, volume geral;
- mudar de paleta e tocar jingles permanentes enquanto um som está no ar;
- sair enquanto um som está no ar;
- conduzir uma peça pela lista de cues, e desfazer um GO;
- o modo espetáculo;
- uma lista de sons em um botão, um trecho repetido que um cue libera, um marcador que
  dispara um cue, retomar um ensaio, a lista de cues em tela cheia;
- a pré-escuta nos fones enquanto um som está no ar;
- a parada do som no ar com Tocar / Parar no editor;
- um arquivo de som ausente;
- cada mudança feita pelo menu de um botão, depois desfazer e refazer;
- os efeitos mantidos com OK e descartados com Cancelar, o editor de forma de onda;
- a grade e as paletas, um som no ar que não pode ser removido;
- uma longa sessão de mudanças feita de ações aleatórias;
- o carregamento dos sons na memória enquanto botões mudam;
- uma placa de som desconectada e reconectada durante o espetáculo;
- vários sons adicionados a um botão, uma parte repetida e um marcador colocados no editor de
  forma de onda, depois Cancelar, OK, desfazer e refazer;
- a pré-escuta de um som com marcador: nada vai ao ar;
- arquivos de 8 a 192 kHz, uma lista com um arquivo danificado e outro ausente;
- uma placa de som desconectada no meio de um crossfade, e uma noite de ações ao acaso em todo
  tipo de botão, com a placa sendo arrancada de vez em quando;
- uma longa série de cliques e teclas apressados.

O controlador MIDI tem o seu próprio teste ([tests/tst_midi.cpp](../tests/tst_midi.cpp)), assim
como as placas de som ([tests/tst_devices.cpp](../tests/tst_devices.cpp)).

## 3. Verificações manuais

Nenhum teste ouve, olha ou clica como uma pessoa. Antes de publicar, verifique:

- [ ] uma placa de som real: o som é limpo, sem estalos nem cortes;
- [ ] um controlador MIDI real;
- [ ] Windows: instalador e versão portátil, um espetáculo do começo ao fim;
- [ ] macOS: o aplicativo abre e toca;
- [ ] o AppImage a partir de um pendrive;
- [ ] a janela em uma tela pequena e em uma de alta densidade;
- [ ] as novidades da versão, em cada sistema.

## 4. Publicar

Escreva `docs/release-notes/vX.Y.Z.md`, execute novamente as verificações automáticas com a
tag e envie a tag. O GitHub compila cada pacote, inicia-o com `--self-test` em uma máquina
limpa e só publica a versão se tudo passar.
