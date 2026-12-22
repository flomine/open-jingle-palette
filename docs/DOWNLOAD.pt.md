<!-- Tradução de DOWNLOAD.md: manter os arquivos atualizados no mesmo commit. -->

# Baixar

[English](DOWNLOAD.md) | [Français](DOWNLOAD.fr.md) | [Español](DOWNLOAD.es.md) | Português (Brasil)

O Open Jingle Palette é software livre (GNU GPL). Baixe a versão mais recente na
**[página de versões](https://github.com/flomine/open-jingle-palette/releases/latest)**.

## Windows

- **Instalador**: `OpenJinglePalette-<versão>-setup.exe`. Execute-o e siga as etapas;
  o Open Jingle Palette passa então a aparecer no menu Iniciar.
- **Versão portátil**: `OpenJinglePalette-<versão>-windows-x64.zip`. Descompacte-a em qualquer lugar
  (até em um pen drive) e execute `openjp.exe`.

### Aviso do Windows

Os arquivos do Windows ainda não são assinados, então o Windows SmartScreen pode exibir um aviso na primeira
vez: clique em *Mais informações* e depois em *Executar assim mesmo*. Isso é comum em um
programa de código aberto jovem, que ainda foi pouco baixado.

Os arquivos são compilados a partir do código-fonte público pelo
[GitHub Actions](https://github.com/flomine/open-jingle-palette/actions), de modo que a compilação pode
ser verificada.

## macOS (beta)

O macOS é a única plataforma que ainda está em beta: ele é compilado automaticamente, mas foi
pouco testado em Macs de verdade. **Procuramos testadores**: conte-nos no
[rastreador de problemas](https://github.com/flomine/open-jingle-palette/issues) se ele inicia,
toca som e responde a um controlador MIDI, e anexe o registro (veja a seção *Relatar um
problema* do manual).

Baixe `OpenJinglePalette-<versão>-macos-arm64-beta.dmg` (Apple silicon, macOS 14 ou
posterior), abra-o e arraste o *Open Jingle Palette* para *Aplicativos*.

### Aviso do macOS

O aplicativo não é assinado pela Apple; por isso o macOS se recusa a abri-lo com um clique duplo na primeira
vez. Clique nele com o botão direito (ou com Control), escolha *Abrir* e confirme. Se o macOS disser que
o aplicativo está danificado, execute `xattr -dr com.apple.quarantine "/Applications/Open Jingle Palette.app"`
no Terminal. Os Macs com processador Intel ainda não estão cobertos: compile a partir do código-fonte
(veja [Compilar a partir do código-fonte](BUILDING.pt.md)).

## Linux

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

## A partir do código-fonte

Veja [Compilar a partir do código-fonte](BUILDING.pt.md).
