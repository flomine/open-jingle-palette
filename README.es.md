<!-- Traducción de README.md: mantener los archivos al día en el mismo commit. -->

# Open Jingle Palette

[English](README.md) | [Français](README.fr.md) | Español | [Português (Brasil)](README.pt.md)

[![Build](https://github.com/flomine/open-jingle-palette/actions/workflows/build.yml/badge.svg)](https://github.com/flomine/open-jingle-palette/actions/workflows/build.yml)
[![Latest release](https://img.shields.io/github/v/release/flomine/open-jingle-palette)](https://github.com/flomine/open-jingle-palette/releases/latest)
[![License: GPL v3](https://img.shields.io/badge/license-GPL%20v3-blue)](LICENSE)
![Platforms: Linux, Windows and macOS (beta)](https://img.shields.io/badge/platforms-Linux%20%7C%20Windows%20%7C%20macOS%20(beta)-lightgrey)
![8 languages](https://img.shields.io/badge/languages-8-green)
[![Website](https://img.shields.io/badge/website-manual%20and%20downloads-orange)](https://flomine.github.io/open-jingle-palette/)

**Sitio web y manual de usuario: <https://flomine.github.io/open-jingle-palette/>**

Un reproductor de sonidos instantáneo («cartuchera») para **Linux y Windows** (y macOS, en beta): jingles, fondos
musicales, efectos de sonido y música, cada uno lanzado con una sola pulsación.

Los sonidos se organizan en paletas de botones grandes que funcionan igual de bien con un ratón,
un teclado, una pantalla táctil o un controlador MIDI.

![Open Jingle Palette](docs/images/screenshot-dark.es.png)

## ¿Para quién es?

- **Estudios de radio**: jingles, fondos y cortinillas en antena, señal horaria, mezcla
  automática entre jingles, salida hacia un codificador de streaming
- **Teatro y espectáculos en directo**: efectos de sonido y ambientes lanzados desde bambalinas, con
  inicio instantáneo, fundidos, bucles y efectos por sonido; ya hay una lista de cues que se maneja con un
  único botón GO y sonidos enlazados, y los [sonidos activados por los actores](docs/ROADMAP.md) están en camino
- **Eventos, deporte, escuelas, pódcast y concursos**: música de entrada, aplausos, zumbadores,
  sintonías…

Es una reescritura libre en C++/Qt de [Jingle Palette](https://github.com/nagyrobi/Jingle_Palette) 4.4.5,
un programa de Visual Basic 6 para Windows cuyo código fuente se publicó bajo la GNU GPL.
Las paletas creadas con Jingle Palette se pueden importar tal cual.

## Características principales

- Paletas de 1 a 12 filas de botones grandes (5 filas de 6 por defecto; copiar, pegar y mover botones), además de **jingles fijos** siempre visibles en pantalla
- Inicio instantáneo, casi cualquier formato de audio, los sonidos siguen sonando al cambiar de paleta
- **Mezcla auto**, **repetición auto** y **reproducción al pulsar**, global o por botón
- Efectos por botón que se oyen en directo: volumen, ecualizador de 7 bandas, filtros, eco, reverberación, compresor, distorsión, preajustes, tempo y tono
- **Lista de cues** con un botón GO, **sonidos enlazados** que se lanzan con una sola pulsación, un archivo de **proyecto** por espectáculo con sus sonidos
- Para el escenario: parte de un sonido repetida hasta un cue, marcadores que lanzan cues, listas de reproducción y sorteo en un botón, lista de cues a pantalla completa
- **Varias salidas**, con **preescucha** en auriculares
- **Señal horaria**, streams de red, cuenta atrás de siete segmentos con aviso final, barras de espectro, medidor de picos
- **Solo lo que necesita**: las partes del programa que no usa se pueden ocultar en los ajustes
- **Control MIDI**, atajos de teclado, salida auxiliar para un codificador de streaming
- Importa las paletas de Jingle Palette tal cual; interfaz en inglés, francés, italiano, español, alemán, griego, húngaro y portugués de Brasil

También hay un esquema de colores claro:

![Open Jingle Palette, esquema de colores claro](docs/images/screenshot-light.es.png)

Aprenda a usarlo con el [manual de usuario ilustrado](docs/manual/README.es.md), consulte la
[lista completa de funciones y atajos de teclado](docs/FEATURES.es.md) y lo que viene después en
la [hoja de ruta](docs/ROADMAP.es.md).

## Instalación

Descargue la última versión desde la
**[página de versiones](https://github.com/flomine/open-jingle-palette/releases)** (vea también la
[página de descargas](docs/DOWNLOAD.es.md)).

### Windows

- **Instalador**: `OpenJinglePalette-<versión>-setup.exe`. Ejecútelo y siga los pasos;
  Open Jingle Palette aparecerá entonces en el menú Inicio.
- **Versión portátil**: `OpenJinglePalette-<versión>-windows-x64.zip`. Descomprímala
  donde quiera (incluso en una memoria USB) y ejecute `openjp.exe`.

El instalador aún no está firmado, así que Windows SmartScreen puede mostrar una advertencia: haga clic en
*Más información* y después en *Ejecutar de todas formas*.

### macOS (beta)

macOS es la única plataforma que sigue en beta: se compila automáticamente pero se ha probado
poco en Mac reales, por lo que **buscamos probadores**: díganos en el
[gestor de incidencias](https://github.com/flomine/open-jingle-palette/issues) si arranca, reproduce
sonido y responde a un controlador MIDI. Descargue `OpenJinglePalette-<versión>-macos-arm64-beta.dmg`
(Apple silicon, macOS 14 o posterior), ábralo y arrastre *Open Jingle Palette* a
*Aplicaciones*. Apple no ha firmado la aplicación, así que la primera vez haga clic derecho sobre ella, elija
*Abrir* y confirme. Se agradece cualquier informe de problemas.

### Linux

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

Para compilar el programa usted mismo, consulte [Compilación desde el código fuente](docs/BUILDING.es.md).

## Importar desde Jingle Palette

Haga clic en **Importar…** en la pestaña *Paletas* y elija el archivo `palette.ini` que se encuentra en
la carpeta de Jingle Palette. Se añaden todas las paletas con sus botones, volúmenes y
bucles. Las rutas relativas se resuelven a partir de la carpeta del archivo INI; las rutas absolutas de Windows
que no existen en este ordenador se buscan junto al archivo INI, así que
normalmente basta con copiar toda la carpeta de Jingle Palette (con sus sonidos).

## Dónde se guardan los datos

| Qué           | Linux                                                    | Windows                                         |
|---------------|----------------------------------------------------------|-------------------------------------------------|
| Paletas       | `~/.local/share/OpenJinglePalette/OpenJinglePalette/palettes.json` | `%APPDATA%\OpenJinglePalette\OpenJinglePalette\palettes.json` |
| Ajustes       | `~/.config/OpenJinglePalette/OpenJinglePalette.conf`     | Registro, `HKCU\Software\OpenJinglePalette`     |

El archivo de paletas es JSON simple y se escribe de forma atómica después de cada cambio.

## Errores e ideas

¿Ha encontrado un error o le falta una función para su estudio o su espectáculo? Abra por favor una
[incidencia](https://github.com/flomine/open-jingle-palette/issues), en inglés o en
francés:

- [Informar de un error](https://github.com/flomine/open-jingle-palette/issues/new?template=bug_report.yml):
  explique qué hizo, qué ocurrió y qué esperaba, con su versión de Open
  Jingle Palette y de su sistema
- [Sugerir una función](https://github.com/flomine/open-jingle-palette/issues/new?template=feature_request.yml):
  describa cómo la usaría (en antena, durante un espectáculo…)

Antes de abrir una incidencia nueva, compruebe si ya figura o está prevista en la
[hoja de ruta](docs/ROADMAP.es.md).

Para una pregunta, para mostrar cómo usa el programa o para hablar de una idea antes de que
sea una solicitud de función, use las [Discusiones](https://github.com/flomine/open-jingle-palette/discussions).

## Contribuir

Las contribuciones son bienvenidas: código, traducciones, documentación y pruebas en su propio
equipo. Consulte [Compilación desde el código fuente](docs/BUILDING.es.md) para empezar.

## Licencia

Open Jingle Palette es software libre: puede redistribuirlo y/o modificarlo bajo
los términos de la Licencia Pública General de GNU publicada por la Free Software
Foundation, ya sea la versión 3 de la Licencia o (a su elección) cualquier versión posterior.
Consulte [LICENSE](LICENSE).

miniaudio tiene doble licencia: dominio público (Unlicense) y MIT-0.
FFmpeg y SoundTouch se usan como bibliotecas bajo la GNU LGPL; RtMidi tiene una
licencia de tipo MIT.
