<!-- Tradução de BUILDING.md: manter os arquivos atualizados no mesmo commit. -->

# Compilar a partir do código-fonte

[English](BUILDING.md) | [Français](BUILDING.fr.md) | [Español](BUILDING.es.md) | Português (Brasil)

A maioria dos usuários não precisa desta página: versões prontas estão disponíveis na
[página de versões](https://github.com/flomine/open-jingle-palette/releases). Estas
instruções são para desenvolvedores, empacotadores e quem quer experimentar o código mais recente.

## Requisitos

Você precisa de um compilador C++17, CMake 3.21 ou posterior, Qt 6.2 ou posterior (Widgets e
ferramentas Linguist), as bibliotecas do FFmpeg (libavformat, libavcodec, libavutil,
libswresample) e o [SoundTouch](https://www.surina.net/soundtouch/).
O [RtMidi](https://www.music.mcgill.ca/~gary/rtmidi/) é opcional: sem ele, o controle MIDI
fica de fora. O [miniaudio](https://miniaud.io) está incluído em `third_party/`.

## Linux

Debian / Ubuntu:

```sh
sudo apt install build-essential cmake ninja-build pkg-config \
    qt6-base-dev qt6-tools-dev qt6-tools-dev-tools qt6-l10n-tools qt6-svg-dev libgl1-mesa-dev \
    libavformat-dev libavcodec-dev libavutil-dev libswresample-dev libsoundtouch-dev librtmidi-dev
```

Arch Linux:

```sh
sudo pacman -S --needed base-devel cmake ninja qt6-base qt6-tools qt6-svg ffmpeg soundtouch rtmidi
```

Fedora:

```sh
sudo dnf install gcc-c++ cmake ninja-build qt6-qtbase-devel qt6-qttools-devel qt6-qtsvg-devel \
    ffmpeg-free-devel soundtouch-devel rtmidi-devel
```

Depois:

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build          # opcional
sudo cmake --install build      # instala o openjp, seu ícone e a entrada de desktop
```

Para gerar um AppImage portátil, execute `packaging/build-appimage.sh` (ele baixa o
[linuxdeploy](https://github.com/linuxdeploy/linuxdeploy)). O GitHub Actions gera um a
cada push. Enviar uma tag `v*` (por exemplo `v1.0.0-beta.1`) publica uma versão com o
AppImage e um zip da versão para Windows anexados.

Para gerar um Flatpak (o formato do Flathub), execute `packaging/flatpak/build-flatpak.sh`: ele
compila a árvore de trabalho com o runtime KDE, instala-o para o usuário atual e executa as
verificações do Flathub no manifesto e no arquivo appstream. Ele precisa do `flatpak` e dos
pacotes listados no início do script. `packaging/flatpak/prepare-flathub.sh <tag>`
escreve o manifesto a enviar para uma versão. `packaging/flatpak/build-bundle.sh <versão> <pasta>`
gera o `.flatpak` de arquivo único que o CI anexa às versões.

## Windows

O mais simples é o [MSYS2](https://www.msys2.org) com o ambiente UCRT64:

```sh
pacman -S --needed mingw-w64-ucrt-x86_64-{toolchain,cmake,ninja,pkgconf,qt6-base,qt6-tools,qt6-svg,qt6-translations,ffmpeg,soundtouch,rtmidi}
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
windeployqt6 build/openjp.exe
```

Cada push para o GitHub também gera uma pasta do Windows pronta para executar (veja a aba *Actions*),
e as versões a incluem como zip e como instalador feito com o
[Inno Setup](https://jrsoftware.org/isinfo.php) (`packaging/windows/openjp.iss`).

## macOS (beta)

Com o [Homebrew](https://brew.sh):

```sh
brew install cmake ninja qt pkgconf ffmpeg sound-touch rtmidi
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$(brew --prefix qt)"
cmake --build build
sh packaging/macos/build-dmg.sh build <versão> dist   # opcional: gera o .dmg
```

Cada push para o GitHub também gera a imagem de disco (veja a aba *Actions*) e as versões a
anexam. Esta compilação nunca faz a compilação inteira falhar: o suporte ao macOS está em beta e foi
pouco testado em Macs de verdade, então procuramos testadores.

## Traduzir

A interface existe em inglês (os textos originais), francês, italiano, espanhol, alemão,
grego, húngaro e português do Brasil. As traduções ficam em `translations/`, um arquivo `.ts` por idioma
(`openjp_fr.ts`, `openjp_it.ts`, `openjp_es.ts`, `openjp_de.ts`, `openjp_el.ts`, `openjp_hu.ts`, `openjp_pt_BR.ts`). Todo
texto novo da interface precisa ser traduzido em todos eles. Para adicionar um idioma, adicione um arquivo `.ts`
à chamada `qt_add_translations` do `CMakeLists.txt`, execute
`cmake --build build --target openjp_lupdate` e traduza o arquivo com o Qt Linguist. Depois adicione o idioma à lista em
`src/ui/SettingsDialog.cpp` e à documentação das configurações.

A documentação existe em inglês, francês, espanhol e português do Brasil. O inglês é a referência: um arquivo
`NOME.md` tem suas traduções em `NOME.fr.md`, `NOME.es.md` e `NOME.pt.md`, e todos são atualizados no mesmo
commit.

## Testes e publicação

```sh
ctest --test-dir build --output-on-failure           # tudo o que não precisa de hardware
tools/testing/with-virtual-cards.sh build/tests/tst_devices   # PulseAudio, placas de som virtuais
python3 tools/check_release.py --tag vX.Y.Z          # antes de publicar uma versão
build/openjp --self-test                             # também em um pacote instalado
```

No GitHub, cada pacote é iniciado com `--self-test` em uma máquina limpa, e uma tag `v*`
só publica uma versão se tudo passar. `tools/testing/with-virtual-cards.sh` usa um servidor
de som privado: o som do computador não é tocado.

O procedimento completo antes de uma versão está em [RELEASING.pt.md](RELEASING.pt.md).
