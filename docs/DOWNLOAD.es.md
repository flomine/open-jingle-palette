<!-- Traducción de DOWNLOAD.md: mantener los archivos al día en el mismo commit. -->

# Descargar

[English](DOWNLOAD.md) | [Français](DOWNLOAD.fr.md) | Español | [Português (Brasil)](DOWNLOAD.pt.md)

Open Jingle Palette es software libre (GNU GPL). Descargue la última versión desde la
**[página de versiones](https://github.com/flomine/open-jingle-palette/releases/latest)**.

## Windows

- **Instalador**: `OpenJinglePalette-<versión>-setup.exe`. Ejecútelo y siga los pasos;
  Open Jingle Palette aparecerá entonces en el menú Inicio.
- **Versión portátil**: `OpenJinglePalette-<versión>-windows-x64.zip`. Descomprímala en cualquier sitio
  (incluso en una memoria USB) y ejecute `openjp.exe`.

### Advertencia de Windows

Los archivos de Windows aún no están firmados, así que Windows SmartScreen puede mostrar una advertencia la primera
vez: haga clic en *Más información* y después en *Ejecutar de todas formas*. Es lo habitual en un programa
de código abierto joven que todavía se ha descargado poco.

Los archivos se compilan a partir del código fuente público con
[GitHub Actions](https://github.com/flomine/open-jingle-palette/actions), de modo que la compilación
se puede comprobar.

## macOS (beta)

macOS es la única plataforma que sigue en beta: se compila automáticamente pero se ha probado
poco en Mac reales. **Buscamos probadores**: díganos en el
[gestor de incidencias](https://github.com/flomine/open-jingle-palette/issues) si arranca,
reproduce sonido y responde a un controlador MIDI, y adjunte el registro (vea la sección *Informar de un
problema* del manual).

Descargue `OpenJinglePalette-<versión>-macos-arm64-beta.dmg` (Apple silicon, macOS 14 o
posterior), ábralo y arrastre *Open Jingle Palette* a *Aplicaciones*.

### Advertencia de macOS

Apple no ha firmado la aplicación, así que la primera vez macOS se niega a abrirla con un doble clic.
Haga clic derecho (o Control+clic) sobre la aplicación, elija *Abrir* y confirme. Si macOS dice que
la aplicación está dañada, ejecute `xattr -dr com.apple.quarantine "/Applications/Open Jingle Palette.app"`
en el Terminal. Los Mac con procesador Intel aún no están cubiertos: compile a partir del código
fuente (vea [Compilación desde el código fuente](BUILDING.es.md)).

## Linux

Descargue `OpenJinglePalette-<versión>-x86_64.AppImage`, hágalo ejecutable y ejecútelo:

```sh
chmod +x OpenJinglePalette-*.AppImage
./OpenJinglePalette-*.AppImage
```

El AppImage funciona en las distribuciones recientes (2024 y posteriores). Están previstos paquetes para Arch Linux
(AUR) y Flathub.

También puede descargar el **Flatpak**, `OpenJinglePalette-<versión>-x86_64.flatpak`, e instalarlo
con un doble clic en su centro de software, o con:

```sh
flatpak install OpenJinglePalette-*.flatpak
flatpak run io.github.flomine.open-jingle-palette
```

Necesita Flatpak y el repositorio Flathub (la mayoría de las distribuciones los incluyen; descarga por sí solo
el runtime de KDE que necesita). La aplicación se ejecuta en un entorno aislado (sandbox) que puede acceder a su carpeta personal,
a `/media` y a `/run/media`. No hay actualización automática: descargue el archivo nuevo de cada
versión.

## Desde el código fuente

Vea [Compilación desde el código fuente](BUILDING.es.md).
