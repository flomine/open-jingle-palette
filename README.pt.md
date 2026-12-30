<!-- Tradução de README.md: manter os arquivos atualizados no mesmo commit. -->

# Open Jingle Palette

[English](README.md) | [Français](README.fr.md) | [Español](README.es.md) | Português (Brasil)

[![Build](https://github.com/flomine/open-jingle-palette/actions/workflows/build.yml/badge.svg)](https://github.com/flomine/open-jingle-palette/actions/workflows/build.yml)
[![Latest release](https://img.shields.io/github/v/release/flomine/open-jingle-palette)](https://github.com/flomine/open-jingle-palette/releases/latest)
[![License: GPL v3](https://img.shields.io/badge/license-GPL%20v3-blue)](LICENSE)
![Platforms: Linux, Windows and macOS (beta)](https://img.shields.io/badge/platforms-Linux%20%7C%20Windows%20%7C%20macOS%20(beta)-lightgrey)
![8 languages](https://img.shields.io/badge/languages-8-green)
[![Website](https://img.shields.io/badge/website-manual%20and%20downloads-orange)](https://flomine.github.io/open-jingle-palette/)

**Site e manual do usuário: <https://flomine.github.io/open-jingle-palette/>**

Um player de sons instantâneo («cart machine») para **Linux e Windows** (e macOS, em beta): jingles, trilhas,
efeitos sonoros e músicas, cada um disparado com um único toque.

Os sons ficam organizados em paletas de botões grandes, que funcionam igualmente bem com mouse,
teclado, tela sensível ao toque ou controlador MIDI.

![Open Jingle Palette](docs/images/screenshot-dark.pt.png)

## Para quem é?

- **Estúdios de rádio**: jingles, trilhas e vinhetas no ar, hora certa, mixagem automática entre
  jingles, saída para encoder de streaming
- **Teatro e shows ao vivo**: efeitos sonoros e ambientes disparados da coxia, com
  início instantâneo, fades, loops e efeitos por som; uma lista de cues conduzida com um botão
  GO e sons vinculados já existem, os [sons disparados por atores](docs/ROADMAP.pt.md) estão a caminho
- **Eventos, esportes, escolas, podcasts e quizzes**: música de entrada, aplausos, buzinas,
  vinhetas…

É uma reescrita livre em C++/Qt do [Jingle Palette](https://github.com/nagyrobi/Jingle_Palette) 4.4.5,
um programa em Visual Basic 6 para Windows cujo código-fonte foi publicado sob a GNU GPL.
As paletas criadas no Jingle Palette podem ser importadas como estão.

## Destaques

- Paletas de 1 a 12 linhas de botões grandes (5 linhas de 6 por padrão; copiar, colar e mover botões), mais **jingles fixos** sempre na tela
- Início instantâneo, quase qualquer formato de áudio, os sons continuam tocando ao trocar de paleta
- **Mixagem automática**, **repetição automática** e **toque para tocar**, de forma global ou por botão
- Efeitos por botão ouvidos ao vivo: volume, equalizador de 7 bandas, filtros, eco, reverberação, compressor, distorção, predefinições, tempo e tom
- **Lista de cues** conduzida com um botão GO, **sons vinculados** disparados com um único toque, um arquivo de **projeto** por show com os seus sons
- Para o palco: parte de um som repetida até um cue, marcadores que disparam cues, listas de reprodução e sorteio em um botão, lista de cues em tela cheia
- **Várias saídas**, com **pré-escuta** nos fones
- **Hora certa**, streams de rede, contagem regressiva de sete segmentos com aviso de fim, barras de espectro, medidor de picos
- **Só o que você precisa**: as partes do programa que você não usa podem ser ocultadas nas configurações
- **Controle MIDI**, atalhos de teclado, saída auxiliar para um encoder de streaming
- Importa as paletas do Jingle Palette como estão; interface em inglês, francês, italiano, espanhol, alemão, grego, húngaro e português do Brasil

Há também um esquema de cores claro:

![Open Jingle Palette, esquema de cores claro](docs/images/screenshot-light.pt.png)

Aprenda a usá-lo no [manual do usuário ilustrado](docs/manual/README.pt.md), veja a
[lista completa de recursos e atalhos de teclado](docs/FEATURES.pt.md) e o que vem a seguir no
[roteiro](docs/ROADMAP.pt.md).

## Instalação

Baixe a versão mais recente na
**[página de versões](https://github.com/flomine/open-jingle-palette/releases)** (veja também a
[página de download](docs/DOWNLOAD.pt.md)).

### Windows

- **Instalador**: `OpenJinglePalette-<versão>-setup.exe`. Execute-o e siga as etapas;
  o Open Jingle Palette passa então a aparecer no menu Iniciar.
- **Versão portátil**: `OpenJinglePalette-<versão>-windows-x64.zip`. Descompacte-a
  em qualquer lugar (até em um pen drive) e execute `openjp.exe`.

O instalador ainda não é assinado, então o Windows SmartScreen pode exibir um aviso: clique em
*Mais informações* e depois em *Executar assim mesmo*.

### macOS (beta)

O macOS é a única plataforma que ainda está em beta: ele é compilado automaticamente, mas foi
pouco testado em Macs de verdade, então **procuramos testadores**: conte-nos no
[rastreador de problemas](https://github.com/flomine/open-jingle-palette/issues) se ele inicia, toca
som e responde a um controlador MIDI. Baixe `OpenJinglePalette-<versão>-macos-arm64-beta.dmg`
(Apple silicon, macOS 14 ou posterior), abra-o e arraste o *Open Jingle Palette* para
*Aplicativos*. O aplicativo não é assinado pela Apple; por isso, na primeira vez, clique nele com o botão direito, escolha
*Abrir* e confirme. Relatos de problemas são bem-vindos.

### Linux

Baixe `OpenJinglePalette-<versão>-x86_64.AppImage`, torne-o executável e execute-o:

```sh
chmod +x OpenJinglePalette-*.AppImage
./OpenJinglePalette-*.AppImage
```

O AppImage funciona nas distribuições recentes (2024 em diante). Estão previstos pacotes para Arch Linux
(AUR) e Flathub.

Ou baixe o **Flatpak**, `OpenJinglePalette-<versão>-x86_64.flatpak`, e instale-o
com um clique duplo na sua loja de aplicativos, ou com:

```sh
flatpak install OpenJinglePalette-*.flatpak
flatpak run io.github.flomine.open-jingle-palette
```

Ele precisa do Flatpak e do repositório Flathub (a maioria das distribuições os tem; ele baixa sozinho o
runtime KDE de que precisa). O aplicativo roda em um sandbox que pode acessar a sua pasta pessoal,
`/media` e `/run/media`. Não há atualização automática: baixe o novo arquivo a cada
versão.

Para compilar o programa você mesmo, veja [Compilar a partir do código-fonte](docs/BUILDING.pt.md).

## Importar do Jingle Palette

Clique em **Importar…** na aba *Paletas* e escolha o arquivo `palette.ini` que está na
pasta do Jingle Palette. Todas as paletas são adicionadas com seus botões, volumes e
loops. Os caminhos relativos são resolvidos a partir da pasta do arquivo INI; os caminhos
absolutos do Windows que não existem neste computador são procurados ao lado do arquivo INI, de modo que
copiar a pasta inteira do Jingle Palette (com seus sons) costuma bastar.

## Onde os dados são guardados

| O quê         | Linux                                                    | Windows                                         |
|---------------|----------------------------------------------------------|-------------------------------------------------|
| Paletas       | `~/.local/share/OpenJinglePalette/OpenJinglePalette/palettes.json` | `%APPDATA%\OpenJinglePalette\OpenJinglePalette\palettes.json` |
| Configurações | `~/.config/OpenJinglePalette/OpenJinglePalette.conf`     | Registro, `HKCU\Software\OpenJinglePalette`     |

O arquivo de paletas é JSON puro e é gravado de forma atômica após cada alteração.

## Erros e ideias

Encontrou um erro, ou sente falta de um recurso para o seu estúdio ou o seu show? Abra por favor uma
[issue](https://github.com/flomine/open-jingle-palette/issues), em inglês ou em
francês:

- [Relatar um erro](https://github.com/flomine/open-jingle-palette/issues/new?template=bug_report.yml):
  diga o que você fez, o que aconteceu e o que esperava, com a sua versão do Open
  Jingle Palette e do seu sistema
- [Sugerir um recurso](https://github.com/flomine/open-jingle-palette/issues/new?template=feature_request.yml):
  descreva como você o usaria (no ar, durante um show…)

Antes de abrir uma nova issue, veja se ela já consta ou está prevista no
[roteiro](docs/ROADMAP.pt.md).

Para uma pergunta, para mostrar como você usa o programa ou para conversar sobre uma ideia antes
de ela virar um pedido de recurso, use as [Discussões](https://github.com/flomine/open-jingle-palette/discussions).

## Como contribuir

Contribuições são bem-vindas: código, traduções, documentação e testes no seu próprio
equipamento. Veja [Compilar a partir do código-fonte](docs/BUILDING.pt.md) para começar.

## Licença

O Open Jingle Palette é software livre: você pode redistribuí-lo e/ou modificá-lo sob
os termos da Licença Pública Geral GNU, conforme publicada pela Free Software
Foundation, na versão 3 da Licença ou (a seu critério) em qualquer versão posterior.
Veja [LICENSE](LICENSE).

O miniaudio tem licença dupla: domínio público (Unlicense) e MIT-0.
O FFmpeg e o SoundTouch são usados como bibliotecas sob a GNU LGPL; o RtMidi usa
uma licença de estilo MIT.
