<!-- Traducción de 03-playing.md: mantener los archivos al día en el mismo commit. -->

# 3. Reproducir

[English](03-playing.md) | [Français](03-playing.fr.md) | Español | [Português (Brasil)](03-playing.pt.md) · [Contenido](README.es.md) · Anterior: [Llenar una paleta](02-filling-a-palette.es.md) · Siguiente: [Ajustar un sonido](04-adjusting-a-sound.es.md)

## Reproducir y parar

- **Haga clic** en un botón para reproducir su sonido. Empieza inmediatamente: el comienzo de cada
  sonido se mantiene listo en memoria.
- **Haga clic de nuevo** para pararlo (salvo que los modos siguientes digan otra cosa).
- Varios botones pueden sonar a la vez.
- **Parar todo** (tecla **Esc**) detiene todos los sonidos a la vez. No detiene el stream
  de red.

Desde el teclado, pase de un botón a otro con **Tab** y pulse **Espacio** o **Intro**.

## Pausa

Haga clic derecho en un botón que está sonando y elija **Pausar**. El botón parpadea; haga clic en él (o
elija **Reanudar**) para continuar donde se detuvo.

## La pantalla

![La pantalla](images/es/display.png)

La gran cuenta atrás muestra el tiempo restante del último sonido iniciado. Cuando ese sonido
termina, muestra el anterior que sigue sonando. Un bucle muestra *LOOP* en lugar de un tiempo.

Bajo la cuenta atrás, una barra fina muestra hasta dónde ha sonado el sonido, con el tiempo transcurrido y
total (*0:03 / 0:07*) y, cuando hay varios sonidos en el aire, cuántos son. Si el proyecto tiene
una lista de cues, la izquierda de la pantalla muestra el cue que lanzará el próximo **GO**. Entre el texto y la cuenta atrás,
unas barras muestran el espectro del sonido, de los graves a la izquierda a los agudos a la derecha, en verde,
amarillo y rojo, con una marca que cae lentamente tras cada pico (se puede desactivar en los
ajustes). La cuenta atrás
y el reloj se dibujan como una pantalla de siete segmentos; un formato de hora con letras (como
AM/PM) usa la fuente normal.

Unos segundos antes del final (3 por defecto, vea el [capítulo 8](08-settings.es.md)), la
pantalla parpadea en rojo y el botón se rodea de un contorno rojo: es hora de preparar el siguiente sonido.

## Los modos

Los cinco botones de la parte inferior izquierda cambian la forma en que reaccionan los botones. Su atajo de teclado
aparece en su ayuda emergente.

- **Mezcla auto** (tecla **M**): al lanzar un sonido se atenúan los que ya están sonando. El
  fundido dura 1,5 segundos por defecto (vea el [capítulo 8](08-settings.es.md)). Es útil en antena
  para encadenar jingles; en el teatro suele dejarse desactivada, porque un ambiente y un efecto suenan
  juntos.
- **Repetición auto** (tecla **R**): al hacer clic en un botón que está sonando se reinicia desde el principio
  en lugar de pararse.
- **Reproducción al pulsar** (tecla **H**): el sonido suena solo mientras se mantiene pulsado el botón, como
  un timbre. La repetición auto y la reproducción al pulsar se excluyen mutuamente.
- **Asignar** (tecla **A**): el siguiente clic elige el archivo de un botón
  (vea el [capítulo 2](02-filling-a-palette.es.md)).
- **Preescucha** (tecla **P**): los botones suenan solo en los auriculares y no se envía nada a
  antena. Los sonidos que ya están en antena continúan. Haga clic otra vez en el botón para
  pararlo y pulse **P** de nuevo para volver a lo normal. **Preescucha** en el menú de un botón
  hace lo mismo con un solo sonido. Los auriculares se eligen en la pestaña **Salidas** de los
  ajustes, en la última línea.

Cada botón también puede tener su propio modo, sea cual sea el de estos botones
(vea el [capítulo 4](04-adjusting-a-sound.es.md)).

## Volumen

El control **Volumen** fija el nivel de la salida principal. No cambia el
volumen individual de los botones ni la salida auxiliar
(vea el [capítulo 8](08-settings.es.md)).

## La música de otro programa

**Música ⏯** pausa el reproductor de música del ordenador (Spotify, VLC, un navegador…) y
lo reanuda, como la tecla multimedia de un teclado: detenga la música de espera, lance sus
jingles y vuelva a ponerla. No elige la pista ni cambia su volumen. En Linux se pausan los
reproductores que estén sonando; en Windows se envía la tecla multimedia al reproductor que
Windows elija. El botón no está disponible en macOS y se puede ocultar en la pestaña
**Funciones** de los ajustes. Se le puede asignar un pad MIDI.

En Ubuntu, un Firefox instalado como snap rechaza un programa iniciado desde el gestor de archivos. El botón pasa entonces su petición por el gestor de sesión del sistema (`systemd-run`), solo para saber si el reproductor está sonando y para pausarlo o reanudarlo.

## Varias salidas

![La pestaña Salidas del panel lateral](images/es/tab-outputs.png)

Un sonido puede ir a un altavoz distinto de los demás: un teléfono que suena en escena, la lluvia
en los monitores. Configure las salidas en los ajustes ([capítulo 8](08-settings.es.md)), luego
elija **Salida** en el menú de un botón y marque una o varias. En el botón aparece una pequeña
flecha con el número de la salida. Un botón que se deja en *Salida principal* suena como antes.

Un [grupo](13-linked-sounds.es.md) y un [cue](14-cue-list.es.md) también pueden elegir las
salidas; la elección del cue pasa antes que la del grupo, que pasa antes que la del botón.

La pestaña **Salidas** del panel lateral muestra un medidor de nivel y un volumen para cada
salida, incluidos los auriculares.
