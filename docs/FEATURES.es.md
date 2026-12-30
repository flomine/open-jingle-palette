<!-- Traducción de FEATURES.md: mantener los archivos al día en el mismo commit. -->

# Funciones

[English](FEATURES.md) | [Français](FEATURES.fr.md) | Español | [Português (Brasil)](FEATURES.pt.md)

Una lista completa de lo que puede hacer Open Jingle Palette. Para lo que está previsto, consulte la
[hoja de ruta](ROADMAP.es.md).

## Paletas y botones

- Paletas de 1 a 12 filas de botones (5 filas de 6 por defecto), tantas paletas como
  quiera, que se cambian con un clic o con Re Pág / Av Pág; añadir, insertar y eliminar filas y
  columnas (de 3 a 10 columnas); una fila o columna
  con sonidos solo se elimina después de moverlos a botones libres
- **Jingles fijos**: una o dos filas de botones que siguen disponibles sea cual sea la paleta
- Etiqueta y color personalizados para cada botón; elección de la fuente y del tamaño de la etiqueta, de la
  numeración de los botones y de la duración de los jingles que se muestra en los botones
- Volumen de cada botón mostrado en dB o en % (ajuste global)
- Arrastrar y soltar archivos de audio sobre los botones (varios archivos llenan los siguientes botones libres)
- Copiar y pegar un botón con todos sus ajustes (Ctrl+C / Ctrl+V), también entre paletas
  y hacia los jingles fijos; **pegar solo los ajustes** (Ctrl+Mayús+V) aplica volumen, efectos y
  color sin cambiar el sonido
- Mover un botón arrastrándolo con Mayús pulsada (se intercambia con el de destino), copiarlo con
  Ctrl pulsada
- Menú contextual (clic derecho) en cada botón (o la tecla Menú): reproducir, pausar, asignar un archivo,
  etiqueta, color, volumen y efectos, posición de inicio, bucle, modo de reproducción, usar tras la
  señal horaria, vaciar

## Reproducción

- Inicio instantáneo: el comienzo de cada botón se mantiene listo en memoria, de modo que el sonido
  arranca en el instante en que se pulsa el botón
- Reproduce casi cualquier formato de audio mediante FFmpeg: MP3, MP2, MP1, OGG/Vorbis, Opus,
  FLAC, WAV, AIFF, M4A/AAC, WMA, módulos tracker y más
- **Mezcla auto**: al lanzar un jingle se atenúan los que ya están sonando
- **Repetición auto**: pulsar un botón que está sonando lo reinicia en lugar de pararlo
- **Reproducción al pulsar**: el jingle suena solo mientras se mantiene pulsado el botón
- **Modo de reproducción de cada botón**: seguir los botones principales, pulsar de nuevo para parar, pulsar
  de nuevo para reiniciar, o reproducir mientras se mantiene pulsado
- **Protección contra la parada**: un botón protegido sigue sonando cuando se vuelve a pulsar o cuando
  la mezcla auto lanza otro jingle
- Bucle, posición de inicio (punto de cue), posición de fin y retraso para cada botón; pausa y reanudación
- Comprobación previa al show: un botón verifica que cada sonido existe y se decodifica, e informa de lo que falla
- Un sonido que no puede reproducirse se señala en la barra de estado y en el registro; los demás siguen sonando
- Precarga: los sonidos del proyecto se decodifican en memoria, así que no se lee nada del disco durante la reproducción
- Reconexión de la tarjeta de sonido: la reproducción se reanuda cuando vuelve una tarjeta USB
- Recuperación tras un fallo: el show se reabre tal como estaba, con un informe y un registro de eventos
- Deshacer / rehacer y copias de seguridad automáticas fechadas de las paletas
- Modo show: bloquea toda acción de edición durante una función; se desbloquea con una pulsación larga o con un código
- Lista de cues: cues numerados con notas y referencias al guion, que se manejan con un gran botón GO (Espacio),
  seguimiento automático, deshacer GO, retroceder / saltar / ir a un cue para los ensayos, todo en fundido, exportación a PDF, importación / exportación CSV (hoja de cálculo), control MIDI
- Sonidos enlazados: grupos de botones (también de otras paletas y de los jingles fijos) que arrancan con una sola
  pulsación, cada uno con su propio retardo, volumen y acción (parar, fundir a un nivel, fundido de salida, reiniciar)
- Ducking: una voz baja el volumen de los demás sonidos (todos, los de su paleta o los miembros de un grupo) mientras suena,
  con su propia cantidad y sus propios tiempos de bajada y de recuperación
- Lista de cues a pantalla completa: el siguiente cue con su pie y las notas en letra grande (F11)
- Reanudar en ensayo: volver a empezar desde cualquier cue, con los ambientes que deberían sonar
- Parte repetida dentro de un sonido, un número de veces o hasta que un cue la deje terminar
- Marcadores en un sonido que lanzan un cue
- Varios sonidos en un botón: una lista de reproducción con fundido cruzado opcional, o uno elegido
  al azar en cada pulsación
- Editor de forma de onda: zoom, cursor de reproducción y marcadores de inicio, fin, retraso y fundido que se pueden arrastrar
- Control de volumen en cada botón, bloqueado por defecto (clic derecho para desbloquearlo) para que
  no se mueva por accidente
- Normalización de sonoridad (EBU R128) por botón o para toda una paleta, medida en
  segundo plano
- Los sonidos siguen sonando al mostrar otra paleta

## Efectos

Se ajustan para cada botón y se oyen en directo mientras se modifican:

- Volumen
- Ecualizador gráfico de 7 bandas (de 63 Hz a 16 kHz, ±12 dB)
- Distorsión y bit crusher (radio antigua, altavoz dañado, voz de robot)
- Compresor y limitador, para igualar el nivel de un jingle hablado o de un ambiente
- Filtros de paso alto y de paso bajo (24 dB por octava, frecuencia ajustable)
- Reverberación (cantidad, tamaño de la sala, amortiguación) y eco (cantidad, tiempo, repeticiones)
- Preajustes de efectos: teléfono, tras una puerta, megáfono, catedral, sala pequeña
- Reproducción al revés (archivos de hasta 3 minutos)
- Bucle sin cortes: el final de un sonido en bucle se funde con su comienzo
- Variación aleatoria del tono y del volumen en cada reproducción
- Panorama (izquierda / derecha) y anchura estéreo, hasta mono
- Fundido de entrada y de salida para cada botón (hasta 30 s), con forma lineal, logarítmica o en S
- Cambios de tempo, de tono y de velocidad; las cuentas atrás muestran el tiempo real restante

## Proyectos

- **Todo en una memoria USB**: con una carpeta `openjp-data` junto al programa, los ajustes,
  las paletas y las copias de seguridad quedan en la memoria, compartidos por la versión
  portátil de Windows y el AppImage de Linux
- Un **archivo de proyecto** (`.ojp`) conserva un espectáculo completo: paletas, jingles fijos, modos de reproducción y
  la carpeta de sus sonidos
- La **carpeta de sonidos** de un proyecto hace relativas las rutas de sus sonidos, de modo que el proyecto
  se puede llevar a otro ordenador o sistema operativo junto con sus sonidos
- Lista de proyectos recientes; el último proyecto se vuelve a abrir al arrancar
- **Recopilar sonidos**: copia todos los sonidos del proyecto en una carpeta `Sounds` junto al
  archivo de proyecto, para llevar un espectáculo completo en una sola carpeta
- Ventana de **sonidos que faltan**: lista los sonidos que no se encuentran y los vuelve a enlazar
  buscando en una carpeta (por nombre, luego por tamaño y huella del contenido) o señalando un
  archivo, lo que también vuelve a enlazar los demás sonidos de la misma carpeta movida
- Las paletas actuales se pueden guardar como primer proyecto en cualquier momento

## Funciones

- Cada parte del programa se puede ocultar en la pestaña Funciones de los ajustes (lista de cues, sonidos enlazados, stream, señal horaria, jingles fijos, salidas, ventana de volumen y efectos, MIDI, modo show), con sus teclas y acciones MIDI; no se elimina nada y lo que contiene una parte oculta se conserva; las opciones de una parte oculta aparecen atenuadas
- En el primer arranque, una pregunta: mostrar todo o elegir las funciones

## Pantalla

- Gran cuenta atrás de siete segmentos del jingle en el aire, con un aviso de fin de jingle configurable, una barra de progreso, tiempo transcurrido y total, y el número de sonidos en el aire
- El cue que lanzaría GO a continuación, mostrado en la pantalla
- Barras de espectro animadas (24 bandas, de verde a rojo, con marcas de pico que caen), que se pueden desactivar
- Hora, fecha y número de semana, en formatos configurables
- Medidor de picos estéreo
- Tema oscuro pensado para estudios y escenarios en penumbra, y un tema claro para salas luminosas
- Indicadores de esquina de los botones como letras o como iconos, legibles sobre cualquier color de botón
- Botones en relieve, con aspecto 3D (degradado, borde de luz, sombra), que se pueden cambiar a planos
- Un archivo de registro para los informes de errores (versión, sistema, dispositivos, problemas), con un modo detallado opcional y un botón para copiar la información de diagnóstico
- Panel lateral a la derecha o a la izquierda de la ventana, como prefiera

## Señal horaria y streams

- **Señal horaria**: reproduce una señal horaria (seis pitidos integrados o cualquier sonido) en un
  minuto y segundo elegidos, seguida opcionalmente de un jingle, una vez o cada hora; puede atenuar
  antes el stream de red
- Reproducción de radio por Internet y de streams de red (HTTP, HTTPS, Icecast, Shoutcast…)

## Salidas de audio

- Elección del dispositivo de salida de audio; sigue funcionando sin tarjeta de sonido
- **Salida auxiliar**: una copia de los jingles en un segundo dispositivo, con su propio nivel y
  sin verse afectada por el volumen principal, por ejemplo para alimentar un codificador de streaming mediante un
  cable de audio virtual
- **Varias salidas**: hasta siete salidas además de la principal, cada una en un par de canales de
  cualquier tarjeta de sonido; un botón, un grupo o un cue elige en cuáles suena
- **Preescucha** con auriculares: un botón, o las ventanas de forma de onda y de efectos, sin enviar
  nada a antena
- Medidor de nivel, volumen, limitador y retardo (para alinear las salidas) para cada salida
- Si una tarjeta de sonido desaparece, sus sonidos van a la salida principal o a una tarjeta de
  respaldo, y vuelven con ella

## Control

- **Música ⏯**: pausa y reanuda el reproductor de música del ordenador (Linux y Windows)
- Atajos de teclado (más abajo)
- **Control MIDI**: reproducir los botones y los jingles fijos, parar todo, cambiar de paleta o activar y desactivar
  los modos desde un teclado MIDI, un controlador de pads o una mesa de mezclas, configurado por aprendizaje;
  los pads mantenidos pulsados funcionan con la reproducción al pulsar, y los cambios de programa pueden seleccionar la paleta

### Atajos de teclado

| Tecla                | Acción                                               |
|----------------------|------------------------------------------------------|
| Espacio / Intro      | Pulsar el botón con el foco (Tab pasa de un botón a otro) |
| Espacio (modificable) | GO, cuando hay una lista de cues                        |
| Retroceso (modificable) | Deshacer el último GO                                 |
| Esc                  | Parar todos los jingles                              |
| M                    | Mezcla auto sí/no                                    |
| R                    | Repetición auto sí/no                                |
| H                    | Reproducción al pulsar sí/no                         |
| A                    | Modo de asignación: haga clic en un botón para elegir su archivo |
| P                    | Preescucha sí/no: los botones suenan en los auriculares |
| E                    | Nueva paleta                                         |
| N                    | Señal horaria sí/no                                  |
| C                    | Elegir el jingle que suena tras la señal horaria     |
| L                    | Ir a la dirección del stream                         |
| Re Pág / Av Pág      | Paleta anterior / siguiente                          |
| F11                  | Lista de cues a pantalla completa, sí / no           |

## Archivos y ajustes

- Importación de archivos `palette.ini` de Jingle Palette, con conversión automática de
  las rutas de Windows y búsqueda de los archivos movidos
- Exportación e importación de todas las paletas como copia de seguridad JSON
- Paletas guardadas automáticamente y de forma atómica después de cada cambio
- Comprobación de una versión nueva desde el cuadro Acerca de, o al arrancar si está activada
- Interfaz en inglés, francés, italiano, español, alemán, griego, húngaro y portugués de Brasil
- Funciona en Linux y Windows; también se compila una versión **beta** para macOS (Apple silicon) y
  buscamos probadores
