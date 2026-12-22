<!-- Traducción de 05-palettes-and-hot-jingles.md: mantener los archivos al día en el mismo commit. -->

# 5. Paletas y jingles fijos

[English](05-palettes-and-hot-jingles.md) | [Français](05-palettes-and-hot-jingles.fr.md) | Español | [Português (Brasil)](05-palettes-and-hot-jingles.pt.md) · [Contenido](README.es.md) · Anterior: [Ajustar un sonido](04-adjusting-a-sound.es.md) · Siguiente: [Señal horaria y streams](06-time-announce-and-streams.es.md)

## Paletas

Una paleta es una página de botones, 5 filas de 6 por defecto. Use tantas como necesite: una por programa, por
espectáculo, por acto o por escena.

![La pestaña Paletas](images/es/tab-palettes.png)

La pestaña **Paletas** del panel lateral las lista:

- Haga clic en un nombre, o use **▲** / **▼** (teclas **Re Pág** / **Av Pág**), para mostrar una
  paleta. Los sonidos que están sonando siguen sonando al cambiar de paleta.
- **Nueva** (tecla **E**) crea una paleta vacía.
- **Renombrar** (o haga doble clic en el nombre).
- **Duplicar** hace una copia, por ejemplo para preparar una variante de un espectáculo.
- **Normalizar la paleta** lleva todos sus sonidos a la misma sonoridad (vea *Ajustar un
  sonido*).
- **Eliminar** pide confirmación y se niega mientras suene un sonido de la paleta.

## Filas y columnas

Cada paleta tiene de 1 a 12 filas y de 3 a 10 columnas, por ejemplo 4 columnas en una
pantalla táctil pequeña. El recuadro **Cuadrícula** en la parte inferior de la pestaña **Paletas** muestra el
tamaño. **+ fila** y **+ columna** añaden una al final o a la derecha; **− fila** y
**− columna** eliminan la última.

Para trabajar en medio de la paleta, haga clic derecho en un botón y use su submenú **Fila** o
**Columna**: insertar antes o después de él, o eliminarlo. Las filas o columnas siguientes
se desplazan con él, y los botones conservan sus ajustes.

![Los submenús Fila y Columna de un botón](images/es/row-menu.png)

Una fila o columna que contiene sonidos nunca se elimina con sus sonidos. El programa nombra
los botones que estorban (por ejemplo «La fila 4 contiene 2 sonidos (botones 19, 22)») y ofrece
moverlos a botones libres, los más cercanos tras la fila o columna, antes de eliminarla.
Si no hay suficientes botones libres, no cambia nada. La cuadrícula no cambia mientras
suene un sonido de la paleta.

Los botones se numeran fila por fila, así que insertar o eliminar una fila o columna cambia el
número de los botones que siguen, lo que importa para las asignaciones MIDI.

## Jingles fijos

La fila situada sobre la paleta contiene los **jingles fijos** (H1, H2…). Permanecen en pantalla
sea cual sea la paleta mostrada: indicativo de la emisora, aplausos, un sonido de apagón, una música para tapar un
problema técnico…

Funcionan como los demás botones: arrastre un archivo sobre ellos, haga clic derecho para ver su menú.
Los ajustes eligen una fila (6 botones), dos filas (12 botones) o ninguna
(vea el [capítulo 8](08-settings.es.md)).

## Proyectos

Para guardar todo un espectáculo en un archivo y llevarlo a otro ordenador con sus sonidos, vea el
[capítulo 12](12-projects.es.md).

## Copias de seguridad y traslados

- **Exportar…** guarda todas las paletas y los jingles fijos en un archivo JSON: una copia de seguridad, o una forma
  de llevarlos a otro ordenador.
- **Importar…** añade las paletas de un archivo así a las actuales. También lee los
  archivos `palette.ini` de Jingle Palette (vea el [capítulo 9](09-coming-from-jingle-palette.es.md)).

El archivo exportado contiene las rutas de los sonidos, no los sonidos en sí. En otro
ordenador, conserve las mismas carpetas o vuelva a asignar los botones que aparezcan como
*archivo no encontrado*.
