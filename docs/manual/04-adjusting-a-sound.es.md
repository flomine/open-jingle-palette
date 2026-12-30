<!-- Traducción de 04-adjusting-a-sound.md: mantener los archivos al día en el mismo commit. -->

# 4. Ajustar un sonido

[English](04-adjusting-a-sound.md) | [Français](04-adjusting-a-sound.fr.md) | Español | [Português (Brasil)](04-adjusting-a-sound.pt.md) · [Contenido](README.es.md) · Anterior: [Reproducir](03-playing.es.md) · Siguiente: [Paletas y jingles fijos](05-palettes-and-hot-jingles.es.md)

Todos estos ajustes pertenecen a un botón y se guardan con la paleta.

## Volumen y efectos

Haga clic derecho en un botón y elija **Volumen y efectos…**:

![La ventana de volumen y efectos](images/es/effects.png)

El volumen está en la parte superior de la ventana; los efectos están en pestañas (*Tono*, *Espacio*, *Dinámica*, *Distorsión*, *Panorama y
fundidos*, *Velocidad*, *Reproducción*).

- **Preajuste** (bajo el volumen): *Teléfono*, *Detrás de una puerta*, *Megáfono*, *Catedral* o
  *Sala pequeña*. Un preajuste sustituye el ecualizador, los filtros, el compresor, el limitador, la distorsión, el bit
  crusher, la reverberación y el eco por unos ajustes ya preparados, que después puede retocar. El volumen, el panorama,
  los fundidos, la velocidad y los ajustes de *Reproducción* se conservan. **Cancelar** lo deshace.
- **Volumen**: de −40 a +12 dB; 0 dB deja el archivo tal como está.
- Pestaña **Tono**, **Ecualizador**: siete bandas de 63 Hz a 16 kHz, ±12 dB cada una. **Plano** las restablece.
- Pestaña **Panorama y fundidos**:
  - *Panorama* desplaza el sonido hacia la izquierda o hacia la derecha (0 es el centro y deja el
    sonido tal como está);
  - *Anchura estéreo*: 100 % deja el sonido tal como está, 0 % (*Mono*) mezcla los dos lados, para
    comprobar cómo se oye el sonido en un receptor mono, y hasta 200 % lo ensancha;
  - *Fundido de entrada* hace que el sonido suba desde el silencio cuando empieza, y *Fundido de salida* hace que
    caiga al silencio antes de su final, de 0 a 30 segundos. Un sonido en bucle solo hace el fundido de entrada
    la primera vez y nunca hace el de salida;
  - *Curva* es la forma de los fundidos: *Lineal*, *Logarítmica* (rápida al principio y después
    lenta, cercana a la manera en que oye el oído) o *Curva en S* (lenta en ambos extremos).
- Pestaña **Tono**, **Filtros**: un filtro de *paso alto* corta los sonidos graves (una voz fina y lejana,
  como la de un teléfono o un walkie-talkie) y un filtro de *paso bajo* corta los agudos (un sonido
  amortiguado, como si se oyera desde la habitación de al lado). Cada uno tiene una frecuencia (paso alto:
  de 20 Hz a 2 kHz, paso bajo: de 500 Hz a 20 kHz) y está *Desactivado* en el extremo de su control. La pendiente es pronunciada, 24 dB
  por octava, y se pueden usar los dos juntos para conservar solo una banda.
- Pestaña **Dinámica**, **Compresor**: baja el sonido cuando supera el *Umbral*, lo que
  iguala el nivel de un jingle hablado o de un ambiente. *Relación* es la intensidad (4:1 convierte
  4 dB por encima del umbral en 1 dB), *Ataque* la rapidez con que se baja el sonido, *Liberación* la rapidez
  con que vuelve, y *Ganancia de compensación* sube todo el sonido después. Está desactivado cuando el
  umbral está en el extremo derecho. Los dos canales bajan juntos, de modo que la imagen estéreo
  no se mueve.
- Pestaña **Dinámica**, **Limitador**: nada supera el *Techo*. Actúa al instante, de modo que ningún pico
  pasa, y es lo último de la cadena, después de la reverberación. Está desactivado en el extremo
  derecho.
- Pestaña **Distorsión**, **Distorsión**: la *Saturación* (0 % la desactiva) amplifica el sonido y lo redondea,
  como un amplificador saturado o un altavoz dañado.
- Pestaña **Distorsión**, **Bit crusher**: *Profundidad de bits* y *Frecuencia de muestreo* vuelven el sonido más tosco, como
  un aparato digital antiguo o una voz de robot. Ambos están desactivados en el extremo derecho. Va antes del
  compresor en la cadena.
- Pestaña **Espacio**, **Reverberación**: *Cantidad* (0 % la desactiva), *Tamaño de la sala* y *Amortiguación*.
- Pestaña **Espacio**, **Eco**: *Cantidad* (0 % lo desactiva), *Tiempo del eco* (de 20 ms a 1,5 s, el tiempo
  entre el sonido y su eco) y *Repeticiones* (cuánto de cada eco vuelve, hasta
  90 %: cuanto más, más dura el eco). Cada eco es más suave que el anterior.
- Pestaña **Velocidad**:
  - *Tempo* hace el sonido más rápido o más lento sin cambiar su tono;
  - *Tono* lo hace más agudo o más grave, en semitonos, sin cambiar su tempo;
  - *Velocidad de lectura* cambia las dos cosas a la vez, como un tocadiscos.

  Las cuentas atrás muestran el tiempo real de reproducción, velocidad incluida.
- Pestaña **Reproducción**, **Al revés**: reproduce el sonido desde su final hasta su comienzo. El sonido se mantiene en
  memoria mientras suena, así que funciona con archivos de hasta 3 minutos, no con un stream. El
  cambio se oye en la siguiente reproducción.
- Pestaña **Reproducción**, **Bucle sin cortes**: el *Fundido cruzado* mezcla el final de un sonido en bucle con su
  comienzo, de modo que la unión no se oye (útil para ambientes y fondos musicales). Cada vuelta del bucle se hace
  más corta en la duración del fundido cruzado, que se limita a un tercio del sonido. Solo actúa en un botón
  con bucle, y está desactivado en el extremo izquierdo.
- Pestaña **Reproducción**, **Variación aleatoria**: el *Tono* (hasta ± 3 semitonos) y el *Volumen* (hasta ± 6 dB)
  cambian en una cantidad aleatoria en cada reproducción, de modo que un sonido que se repite, como pasos o
  aplausos, no suena exactamente igual cada vez. Ambos están desactivados en el extremo izquierdo.

Los cambios se oyen de inmediato mientras suena el sonido; los cambios de velocidad tardan alrededor de un
segundo. **Reproducir / Parar** reproduce el botón sin salir de la ventana. **Restablecer todo**
vuelve al sonido original, **Cancelar** olvida los cambios y **Aceptar** los conserva.

Con **Mostrar el volumen de cada botón en % en lugar de dB** (Ajustes), el control funciona en
porcentaje del nivel original: 100 % es 0 dB, 50 % son unos −6 dB, hasta 400 %.

Los botones con un volumen muestran **dB** (o **%**), y los botones con efectos muestran **FX**.

## El editor de forma de onda

![El editor de forma de onda](images/es/waveform.png)

**Forma de onda…** en el menú del botón muestra la forma del sonido y permite fijar
todo a ojo en lugar de teclear segundos:

- los marcadores de **inicio** (verde) y de **fin** (rojo) cortan el principio y el final: lo que queda
  fuera se atenúa. Arrastrar el fin hasta el extremo del archivo significa «reproducir hasta el final»;
- el marcador de **retraso** (amarillo, mitad inferior) fija el retardo de la primera reproducción;
- los marcadores de **fundido de entrada** y de **fundido de salida** (azul, mitad superior) fijan los fundidos, y la
  curva elegida en *Volumen y efectos…* se dibuja sobre la forma de onda;
- la **rueda** del ratón hace zoom alrededor del puntero, **Mayús + rueda** desplaza, y los botones
  bajo la forma de onda acercan o alejan, muestran todo el sonido o solo la parte que se reproduce.

Bajo la forma de onda:

- **Repetir una parte del sonido** añade dos marcas violetas. Lo que hay entre ellas se reproduce
  tantas veces como indique y después el sonido continúa. Con **0** se repite hasta que algo la
  termine: un cue o un grupo con la acción *Terminar la parte repetida*, o la misma línea del
  menú del botón. Primero se acaba la vuelta en curso, así que la música no pierde el compás. Una
  introducción puede durar lo que necesiten los actores, y después llega el final. La parte
  repetida ocupa el lugar del *Bucle*;
- **Añadir un marcador** pone un marcador donde está sonando el sonido. Dele un tiempo, un nombre
  y el **cue que lanza**: cuando el sonido llega a él, ese cue de la
  [lista de cues](14-cue-list.es.md) empieza por sí solo. Un marcador sin cue es solo una
  referencia.

*Reproducir / Parar* detiene el sonido si está sonando; si no, reproduce el botón en los auriculares si están configurados
([capítulo 8](08-settings.es.md)) y, si no, en la salida principal; cada cambio se oye al instante y un
cursor blanco sigue la reproducción. *Cancelar* restablece los valores anteriores. La forma de onda
solo está disponible para archivos locales.

## Posición de inicio

**Posición de inicio…** salta el principio del sonido: un silencio, una cuenta previa, una introducción larga.
Introduzca el número de segundos. Mientras suena el sonido, el menú también ofrece
**Empezar aquí**, que toma la posición actual.

Los bucles vuelven a la posición de inicio, no al principio del archivo. El botón
muestra **CUE**.

## Posición de fin

**Posición de fin…** corta el final del sonido: una cola larga, un silencio, un final no deseado.
Introduzca el número de segundos, contados desde el principio del archivo (0 reproduce hasta el
final). Mientras suena el sonido, el menú también ofrece **Parar aquí**, que toma la
posición actual. Surte efecto la próxima vez que empiece el sonido. Los bucles también vuelven
al principio cuando llegan a la posición de fin.

## Retraso

**Retraso…** hace que el sonido empiece un poco más tarde que su posición de inicio, solo la primera
vez. Es independiente de la posición de inicio para que los bucles sigan usando toda la región
recortada: la primera reproducción empieza tras el retraso y después cada vuelta del bucle regresa a la
posición de inicio. Por ejemplo, con una posición de inicio de 2 s y un retraso de 1 s, el
sonido empieza en 3 s y los bucles vuelven a 2 s.

## El control de volumen

Cada botón lleva un control de volumen fino a lo largo de su borde derecho, con un candado encima.
Está **bloqueado** al principio, para que un roce accidental o un movimiento de la rueda nunca cambie un
nivel durante un espectáculo: un clic en un control bloqueado simplemente reproduce el botón. **Haga clic derecho
en el control** para desbloquearlo (el candado se abre y el tirador se ilumina), y después arrástrelo o
use la rueda del ratón sobre él (medio decibelio por muesca); la línea marca 0 dB, el
nivel original. Haga clic derecho de nuevo para bloquearlo. El control cambia el mismo volumen que
*Volumen y efectos…*. Se puede ocultar en los ajustes.

## Normalizar el nivel

Los sonidos vienen de todas partes y rara vez tienen la misma sonoridad. **Normalizar el nivel** (en
el menú del botón) lleva el sonido a un objetivo común, medido como lo hacen las emisoras
(EBU R128, en LUFS), además del volumen propio del botón. La primera vez, el programa
mide el archivo en segundo plano (la barra de estado muestra el progreso) y guarda el
resultado en la biblioteca, de modo que los siguientes arranques son instantáneos. El botón muestra **LU** mientras
está normalizado.

Para hacerlo con toda una paleta a la vez, use **Normalizar la paleta** en la pestaña *Paletas*;
haga clic de nuevo para desactivar la normalización. El objetivo se fija en los ajustes
(−23 LUFS por defecto, la norma europea de radiodifusión). Un archivo silencioso, o uno que
no se puede leer, se deja sin cambios.

## Bucle

**Bucle** (en el menú) reproduce el sonido una y otra vez hasta que se para: ideal para
ambientes y fondos musicales. El botón muestra **⟳** y la pantalla muestra *LOOP*.

## Varios sonidos en un botón

![Los sonidos de un botón](images/es/sound-list.png)

**Varios sonidos…** en el menú del botón pone más de un sonido en el botón. Una pulsación:

- **los reproduce todos, uno tras otro**: una lista de reproducción, para la música antes de la
  función o durante el intermedio. El **fundido cruzado** superpone el final de cada sonido y el
  comienzo del siguiente; en *Ninguno* se suceden sin huecos. Con *Bucle*, la lista vuelve a
  empezar después del último. Los fundidos de entrada y de salida del botón son los de toda la
  lista;
- o **reproduce uno, elegido al azar**, nunca el mismo dos veces seguidas: pasos, golpes en la
  puerta o risas que no parecen grabados. Con *Bucle*, se repite el sonido elegido.

El volumen, los efectos y las salidas del botón valen para todos sus sonidos; el inicio, el fin,
el retraso, la parte repetida y los marcadores pertenecen al primero. *Normalizar el nivel* mide
cada sonido. Un archivo que falta o no se puede leer se salta. El botón muestra **♫** (**?** si es
al azar) con el número de sonidos, y la pantalla nombra el que suena.

## Modo de reproducción

**Modo de reproducción** da al botón su propio comportamiento, digan lo que digan los botones de modo principales:

![El menú del modo de reproducción](images/es/play-mode-menu.png)

- **Seguir los botones principales** (por defecto): deciden la repetición auto y la reproducción al pulsar.
- **Pulsar de nuevo para parar** (insignia **STOP**).
- **Pulsar de nuevo para reiniciar** (insignia **REP**).
- **Reproducir mientras se mantiene pulsado** (insignia **HOLD**): para un sonido que debe durar exactamente lo mismo
  que un gesto.

**No interrumpir (ignora las pulsaciones y la mezcla auto)** (insignia **KEEP**) protege un sonido: una
segunda pulsación no hace nada y la mezcla auto no lo atenúa. Solo lo detienen **Parar** en su menú,
**Parar todo** o el final del sonido. Es útil para un ambiente que debe sobrevivir
a los efectos que suenan encima.
