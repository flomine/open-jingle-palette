<!-- Traducción de 02-filling-a-palette.md: mantener los archivos al día en el mismo commit. -->

# 2. Llenar una paleta

[English](02-filling-a-palette.md) | [Français](02-filling-a-palette.fr.md) | Español | [Português (Brasil)](02-filling-a-palette.pt.md) · [Contenido](README.es.md) · Anterior: [Primeros pasos](01-getting-started.es.md) · Siguiente: [Reproducir](03-playing.es.md)

## Asignar sonidos

Hay tres formas de poner un sonido en un botón:

- **Arrastrar y soltar** uno o varios archivos de audio desde su gestor de archivos sobre un botón.
  Varios archivos llenan los siguientes botones libres, por orden.
- **Modo de asignación**: haga clic en **Asignar** (tecla **A**). Todos los botones se rodean de un contorno
  morado; haga clic en uno y elija su archivo.

  ![Modo de asignación](images/es/assign-mode.png)

- **Menú del botón**: haga clic derecho en un botón y elija **Asignar un archivo…**.

Casi cualquier formato de audio sirve: MP3, WAV, FLAC, OGG, Opus, M4A/AAC, WMA, AIFF, MP2…
Un botón que está sonando no se puede modificar: párelo antes.

## El menú del botón

Haga clic derecho en un botón (o pulse la tecla **Menú** cuando tiene el foco) para abrir su menú:

![El menú de un botón](images/es/button-menu.png)

- **Reproducir** / **Parar** y **Pausar** / **Reanudar**
- **Asignar un archivo…**
- **Etiqueta…**: texto que se muestra en el botón en lugar del nombre del archivo
- **Color**: diez colores predefinidos, **Otro…** para cualquier color, o **Sin color**
- **Volumen y efectos…** y **Posición de inicio…** (vea el [capítulo 4](04-adjusting-a-sound.es.md))
- **Bucle** y **Modo de reproducción** (vea el [capítulo 4](04-adjusting-a-sound.es.md))
- **Reproducir tras la señal horaria** (vea el [capítulo 6](06-time-announce-and-streams.es.md))
- **Vaciar**: vacía el botón
- **Copiar**, **Pegar** y **Pegar solo los ajustes** (vea más abajo)
- **Fila** y **Columna**: insertar o eliminar una fila o columna (vea el [capítulo 5](05-palettes-and-hot-jingles.es.md))
- Abajo, en gris: la ruta completa del archivo

## Copiar y pegar

**Copiar** (**Ctrl+C** con el puntero sobre el botón) memoriza un botón con todos sus
ajustes: sonido, etiqueta, color, volumen, efectos, posiciones de inicio y de fin, bucle y modo de
reproducción. **Pegar** (**Ctrl+V**) lo coloca en otro botón, en la misma paleta, en otra
paleta o entre los jingles fijos. Si el destino ya tiene un sonido, el programa pregunta
antes de reemplazarlo.

**Pegar solo los ajustes** (**Ctrl+Mayús+V**) aplica únicamente el volumen, los efectos y el
color a un botón que ya tiene un sonido, el cual conserva su sonido, su etiqueta y su modo de reproducción.
Es una forma rápida de dar el mismo volumen y los mismos efectos a varios botones.

Un botón que está sonando no se puede modificar, así que no se pega nada sobre él.

## Mover y copiar arrastrando

Una simple pulsación reproduce el botón al instante, así que para arrastrar uno, mantenga pulsada **Mayús** (para moverlo) o
**Ctrl** (para copiarlo) mientras pulsa y arrastra, y suéltelo sobre otro botón, en la
paleta o entre los jingles fijos.

- **Mayús + arrastrar** mueve el botón. Si el destino tiene un sonido, los dos botones se intercambian
  de sitio, de modo que no se pierde nada.
- **Ctrl + arrastrar** copia el botón con todos sus ajustes. Si el destino tiene un sonido,
  el programa pregunta antes de reemplazarlo.

Un botón que está sonando no se puede mover ni reemplazar.

## Etiquetas y colores

Por defecto un botón muestra el nombre de su archivo, con los guiones bajos sustituidos por espacios
(`Door_slam.wav` pasa a ser *Door slam*). Use **Etiqueta…** para escribir otra cosa, por
ejemplo un número de cue o un nombre más corto. Déjela vacía para volver al nombre del archivo.

Los colores ayudan a encontrar un sonido de un vistazo: por ejemplo un color por tipo de sonido
(ambientes, efectos, música) o por personaje. El texto se vuelve oscuro automáticamente sobre los colores
claros.

La fuente, el tamaño de las etiquetas y lo que se muestra en las esquinas se eligen en los
ajustes (vea el [capítulo 8](08-settings.es.md)).
