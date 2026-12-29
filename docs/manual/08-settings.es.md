<!-- Traducción de 08-settings.md: mantener los archivos al día en el mismo commit. -->

# 8. Ajustes

[English](08-settings.md) | [Français](08-settings.fr.md) | Español | [Português (Brasil)](08-settings.pt.md) · [Contenido](README.es.md) · Anterior: [Control MIDI](07-midi.es.md) · Siguiente: [Si viene de Jingle Palette](09-coming-from-jingle-palette.es.md)

Haga clic en **Ajustes**, abajo a la derecha. La ventana tiene siete pestañas: **Funciones**, **Audio**, **Salidas**,
**Lista de cues**, **Modo show**, **Pantalla** y **Botones de jingle**.

![La ventana de ajustes](images/es/settings.png)

## Funciones

La primera pestaña de la ventana de ajustes, **Funciones**, lista las partes del programa
que se pueden ocultar: la lista de cues, los sonidos enlazados, el stream, la señal horaria, los jingles
fijos, las salidas y la preescucha, la ventana de volumen y efectos de un botón, MIDI y modo show. Desmarque lo que no use.

- Una parte oculta desaparece de la ventana, y sus teclas y acciones MIDI dejan de funcionar, de modo
  que una tecla nunca lance algo que no se ve.
- No se elimina nada. Un proyecto que contiene cues, grupos o jingles fijos los conserva, y la
  ventana lo indica bajo la parte desmarcada. Vuelva a marcarla y todo regresa.
- **Mostrar todo** marca todas las casillas.
- Las opciones de una parte desactivada (las teclas de la lista de cues, las filas de jingles fijos) aparecen
  atenuadas en sus pestañas.

En el primerísimo arranque, el programa pregunta si se muestra todo o si quiere elegir.

## Audio

- **Dispositivo de salida**: la tarjeta de sonido o la salida que se usa. *Predeterminado del sistema* sigue los
  ajustes del sistema. Si falta el dispositivo elegido, el programa usa el predeterminado y lo
  indica; sin ningún dispositivo, sigue funcionando en silencio.
- **Salida auxiliar**: un segundo dispositivo que recibe una copia de los sonidos, por ejemplo
  un cable de audio virtual que alimenta un codificador de streaming, o una grabadora. El control principal de **Volumen**
  no la afecta, de modo que bajar los altavoces del estudio nunca cambia lo que se
  envía. **Nivel auxiliar** fija su propio nivel.
- **Fundido de la mezcla auto**: cuánto tarda la mezcla auto en atenuar los demás sonidos.
- **Objetivo de normalización**: la sonoridad, en LUFS, a la que se llevan los botones normalizados
  (−23 por defecto).

## Salidas

![La pestaña Salidas](images/es/settings-outputs.png)

Una salida es un par de canales de una tarjeta de sonido. Además de la salida principal, elegida
en la pestaña *Audio*, se pueden configurar hasta siete más: un altavoz entre bastidores para un
teléfono que suena en escena, los monitores, el vestíbulo… La última línea es la de los
**auriculares**, que sirven para la [preescucha](03-playing.es.md#los-modos).

- **Nombre**: el nombre que aparece en los menús. Es libre: *Bastidores*, *Vestíbulo*.
- **Tarjeta de sonido** y **Canales**: dónde está conectada la salida. Una tarjeta con cuatro u
  ocho salidas puede servir para varias líneas, cada una en su par de canales.
- **Limitador**: ningún sonido sale por encima de este nivel. Está en −0,1 dB, lo justo para
  evitar la distorsión de varios sonidos fuertes a la vez. 0 dB lo desactiva.
- **Retardo**: retiene la salida hasta 500 ms, para que dos salidas se oigan a la vez. Una salida en una segunda tarjeta de sonido llega con unos 0,05 a 0,1 s de retraso: ponga un retardo a la salida principal y auméntelo hasta que desaparezca el eco. Deje 0 cuando las salidas no se oigan juntas.
- **Respaldo**: cuando la tarjeta de sonido de esta salida no está conectada, sus
  sonidos van a la salida principal en lugar de perderse.
- **Respaldo de la salida principal**: la tarjeta de sonido que toma el relevo si la de la
  salida principal se desconecta durante una función, hasta que vuelva.

Estos ajustes pertenecen al ordenador, no al proyecto. Un proyecto solo recuerda los números de
las salidas que usan sus botones: en otro ordenador, configure los mismos números con las
tarjetas de sonido que haya allí.

## Lista de cues

- **Tecla GO**: la tecla que lanza el siguiente cue (Espacio por defecto).
- **Tecla Deshacer GO**: la tecla que deshace el último GO (Retroceso por defecto).
- **Duración de Todo en fundido**: el tiempo que tarda **Todo en fundido** en bajarlo todo.

Estas opciones aparecen atenuadas cuando la lista de cues está desactivada en **Funciones**.

## Pantalla

- **Aviso de final**: cuántos segundos antes del final se ponen en rojo la pantalla y el botón;
  0 desactiva el aviso. **Color de aviso** elige su color.
- **Formato de la hora** y **Formato de la fecha**: por ejemplo `HH:mm:ss` y `dddd d MMMM yyyy`; la
  **Vista previa** muestra el resultado.
- **Mostrar el espectro del sonido en la pantalla**: las barras entre el texto y la cuenta atrás
  (activado por defecto). Se omiten cuando la ventana es demasiado estrecha.
- **Mantener la ventana por encima de las demás**: útil cuando otro programa funciona en la misma
  pantalla.
- **Idioma**: inglés, francés, italiano, español, alemán, griego, húngaro, portugués de Brasil o el idioma del sistema. Cambia en el siguiente
  arranque.
- **Esquema de colores**: oscuro (el predeterminado, agradable a la vista en un estudio en penumbra) o claro
  (para una sala luminosa). Cambia al instante, sin reiniciar. El reloj y el medidor de nivel
  permanecen sobre una pantalla oscura en ambos.
- **Registro detallado (cada pulsación de un botón)**: el archivo de registro siempre anota los problemas y
  los eventos útiles; esto escribe además cada botón pulsado, para encontrar un problema que ocurrió
  durante un espectáculo (vea [Resolución de problemas](11-troubleshooting.es.md)).
- **Panel lateral**: a la derecha (el predeterminado) o a la izquierda. El panel de pestañas (paletas, hora, stream,
  proyecto, grupos) cambia de lado al instante, por ejemplo para adaptarse a un operador zurdo o
  a la disposición de la mesa.
![Ajustes, esquema claro](images/es/settings-light.png)
- **Buscar una nueva versión al iniciar**: pregunta a GitHub por la última versión y muestra un
  enlace cuando hay una más reciente. No se envía nada más. La misma comprobación está disponible en cualquier
  momento en **Acerca de**.
- **Ajustes guardados en**: solo se muestra cuando el programa usa una carpeta
  `openjp-data`, por ejemplo en una memoria USB; indica cuál (véase [Todo en una memoria
  USB](12-projects.es.md#todo-en-una-memoria-usb)).

## Botones de jingle

- **Fuente de la etiqueta**, **Negrita** y **Tamaño máximo de etiqueta**: las etiquetas se reducen para caber en
  botones pequeños pero nunca crecen más allá de este tamaño.
- **Mostrar los números de los botones** y **Mostrar la duración de los jingles inactivos**: los pequeños textos de las
  esquinas.
- **Mostrar el volumen de cada botón en % en lugar de dB**: el control de volumen y la insignia
  usan el porcentaje del nivel original (100 % es 0 dB). Los archivos no se ven afectados.
- **Mostrar un control de volumen en cada botón**: el control bloqueable a lo largo del borde derecho.
- **Mostrar los indicadores de los botones como iconos**: bucle, modo de reproducción, posición de inicio,
  volumen, normalización, efectos y no interrumpir aparecen como pequeños iconos sobre discos oscuros
  en lugar de letras (vea [Primeros pasos](01-getting-started.es.md)).
- **Botones en relieve (aspecto 3D)**: un degradado, un borde de luz y una sombra dan algo de
  relieve a los botones; un botón pulsado o que está sonando se hunde. Desmárquelo para tener botones planos.
- **Jingles fijos**: ninguno, una fila (6 botones) o dos filas (12 botones).
