<!-- Traducción de 11-troubleshooting.md: mantener los archivos al día en el mismo commit. -->

# 11. Resolución de problemas

[English](11-troubleshooting.md) | [Français](11-troubleshooting.fr.md) | Español | [Português (Brasil)](11-troubleshooting.pt.md) · [Contenido](README.es.md) · Anterior: [Usarlo en el teatro](10-theatre.es.md) · Siguiente: [Proyectos](12-projects.es.md)

## No hay sonido

- Mire el mensaje de la parte inferior de la ventana. *No se pudo abrir ningún dispositivo de audio;
  funcionando sin sonido* significa que no funciona ninguna salida: compruebe que la tarjeta de sonido está
  conectada y no la usa en exclusiva otro programa, y vuelva a elegirla en
  **Ajustes → Dispositivo de salida**.
- Compruebe el control principal de **Volumen**, el volumen del botón (**Volumen y efectos…**)
  y el volumen del sistema.
- Si conectó una tarjeta de sonido USB después de arrancar el programa, elíjala en los ajustes.

## Un botón está rojo

- **archivo no encontrado**: el archivo se movió, se renombró o se eliminó. Haga clic derecho en el botón y
  elija **Asignar un archivo…** para localizarlo de nuevo. La ruta completa esperada se muestra en la
  parte inferior del menú del botón.
- **no se puede reproducir**: el archivo existe pero no se puede decodificar. Sitúe el puntero sobre el botón para ver
  el motivo, e intente convertir el archivo a WAV o MP3.

## El stream no se reproduce

- Compruebe la dirección en un navegador web o en otro reproductor.
- *Falló la conexión* va seguido del motivo que da el servidor. Algunas emisoras necesitan
  la dirección exacta del stream (a menudo termina en `.mp3`, `.aac` o `/live`), no la
  dirección de su sitio web.

## MIDI no hace nada

- Conecte el controlador antes de abrir la ventana MIDI y después elíjalo en
  **Entrada MIDI**.
- Pulse un pad con la ventana MIDI abierta: si no aparece nada como *Recibido*, el sistema no
  ve el controlador. En Windows, cierre los demás programas que puedan estar usándolo.
- Mientras la ventana MIDI está abierta, el controlador no reproduce nada: ciérrela.

## Windows avisa sobre el instalador

El instalador aún no está firmado, así que Windows SmartScreen muestra *Windows protegió su
PC*. Haga clic en **Más información** y después en **Ejecutar de todas formas**.

## macOS no abre la aplicación

La versión de macOS está en beta y Apple no la ha firmado. Haga clic derecho en la aplicación, elija
**Abrir** y confirme. Si macOS dice que la aplicación está dañada, ejecute
`xattr -dr com.apple.quarantine "/Applications/Open Jingle Palette.app"` en el Terminal.

## El AppImage no arranca (Linux)

- Hágalo ejecutable: `chmod +x OpenJinglePalette-*.AppImage`.
- Si un error menciona FUSE, instálelo (`libfuse2` en la mayoría de las distribuciones, `libfuse2t64`
  en Ubuntu 24.04) o inicie el AppImage con `--appimage-extract-and-run`.

## El idioma no cambió

El idioma elegido en los ajustes se aplica en el siguiente arranque.

## Empezar de cero

Las paletas y los ajustes se guardan aquí:

| Qué | Linux | Windows |
|-----|-------|---------|
| Paletas | `~/.local/share/OpenJinglePalette/OpenJinglePalette/palettes.json` | `%APPDATA%\OpenJinglePalette\OpenJinglePalette\palettes.json` |
| Ajustes | `~/.config/OpenJinglePalette/OpenJinglePalette.conf` | Registro, `HKCU\Software\OpenJinglePalette` |

Cierre el programa y renombre estos archivos (no los elimine, pueden ser útiles para
informar de un problema): arrancará de nuevo como el primer día.

## Informar de un problema

El programa mantiene un **archivo de registro** que ayuda a encontrar la causa de un problema. Anota la
versión, el sistema, los dispositivos de audio y MIDI, y los eventos útiles: sonidos que no se pueden
encontrar o reproducir, proyectos abiertos y guardados, mediciones fallidas, un stream que
se detiene y los mensajes de error de Qt y FFmpeg. Nunca se envía nada a ninguna parte: usted decide
si lo comparte. Su carpeta personal aparece escrita como `~`.

- El registro es `openjp.log`, en la carpeta `logs` junto a las paletas (vea la tabla
  anterior). Las tres últimas ejecuciones se conservan como `openjp.1.log`, `openjp.2.log` y `openjp.3.log`.
- En **Acerca de**, **Abrir la carpeta del registro** lo muestra y **Copiar la información de diagnóstico**
  copia la versión, el sistema y las últimas líneas del registro, listas para pegar en un informe.
- Un registro que no termina con *Cerrado con normalidad* corresponde a una ejecución que se interrumpió
  (un fallo, o se apagó el ordenador).
- Para encontrar un problema que ocurre durante un espectáculo, marque de antemano **Registro detallado (cada pulsación de un
  botón)** en los [ajustes](08-settings.es.md): entonces también se escribe cada botón pulsado.
  Desmárquelo después, el archivo crece más deprisa.

## ¿Sigue atascado?

Abra una [incidencia](https://github.com/flomine/open-jingle-palette/issues/new?template=bug_report.yml),
en inglés o en francés, con su versión (que se muestra en **Acerca de**) y su sistema, y pegue la información
de diagnóstico copiada desde **Acerca de**.
