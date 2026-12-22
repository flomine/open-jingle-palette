<!-- Traducción de 07-midi.md: mantener los archivos al día en el mismo commit. -->

# 7. Control MIDI

[English](07-midi.md) | [Français](07-midi.fr.md) | Español | [Português (Brasil)](07-midi.pt.md) · [Contenido](README.es.md) · Anterior: [Señal horaria y streams](06-time-announce-and-streams.es.md) · Siguiente: [Ajustes](08-settings.es.md)

> El botón **MIDI** se puede ocultar: si falta, vuelva a marcar MIDI en **Ajustes → Funciones** (vea el [capítulo 8](08-settings.es.md)). Mientras el MIDI está oculto, el puerto está cerrado y ningún mensaje MIDI hace nada.

Un teclado MIDI, un controlador de pads o una mesa de mezclas con MIDI pueden reproducir los botones:
práctico en una cabina pequeña, o para no apartar la vista del escenario.

![La ventana MIDI](images/es/midi.png)

## Configurar un controlador

1. Conecte el controlador y después haga clic en **MIDI** en la parte inferior de la ventana.
2. Elíjalo en **Entrada MIDI**. La ventana confirma que escucha; al pulsar un pad
   se muestra lo que se ha recibido.
3. En la tabla, seleccione una acción, haga clic en **Aprender** (o haga doble clic en la acción) y después
   pulse la tecla, el pad o el botón que quiera usar. La siguiente acción se selecciona automáticamente, de modo que
   toda una fila de pads se aprende en unos segundos.
4. **Vaciar** quita el enlace seleccionado, **Borrar todo** los quita todos.
5. Haga clic en **Aceptar** para conservar los enlaces.

## Qué se puede controlar

- **Botón 1** a **Botón 30**: los botones de la paleta mostrada
- **Jingle fijo H1** a **H12**
- **Parar todo**, **Paleta siguiente**, **Paleta anterior**
- **Mezcla auto**, **Repetición auto**, **Reproducción al pulsar**, **Modo de asignación** y **Señal horaria**
  sí/no

Soltar un pad actúa como soltar el botón del ratón: con la reproducción al pulsar (o un botón en
modo *Reproducir mientras se mantiene pulsado*), el sonido dura mientras se mantenga el pad.

Funcionan tanto las notas como los controladores. Un controlador cuenta como pulsado a partir del valor 64.

**Los mensajes de cambio de programa seleccionan la paleta**: si está marcado, el programa 1 muestra la
primera paleta de la lista, el programa 2 la segunda, y así sucesivamente.

## Conviene saber

- Conecte el controlador antes de abrir la ventana MIDI, o vuelva a elegirlo en la lista.
- Los enlaces se conservan y la misma entrada se abre en el siguiente arranque.
- Mientras la ventana MIDI está abierta, el controlador no reproduce nada.
